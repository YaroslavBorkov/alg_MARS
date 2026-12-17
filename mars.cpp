#include "mars.h"
#include "sbox.h"

#include <algorithm>
#include <stdexcept>
#include <type_traits>

namespace mars {
namespace {

using Word = std::uint32_t;
using State = std::array<Word, 4>;
using Subkeys = std::array<Word, 40>;

// Сложение, вычитание и умножение слов выполняются по модулю 2^32.
static_assert(std::is_same_v<decltype(Word{} + Word{}), Word>);

constexpr Word rotateLeft(Word value, Word count) noexcept {
    const Word shift = count & 31u;
    if (shift == 0) {
        return value;  // В C++ сдвиг 32-битного слова на 32 недопустим.
    }
    return (value << shift) | (value >> (32u - shift));
}

constexpr Word rotateRight(Word value, Word count) noexcept {
    return rotateLeft(value, 32u - (count & 31u));
}

static_assert(rotateLeft(0x80000001u, 0) == 0x80000001u);
static_assert(rotateLeft(0x80000001u, 31) == 0xc0000000u);
static_assert(rotateRight(0x80000001u, 31) == 0x00000003u);
static_assert(rotateRight(0x80000001u, 32) == 0x80000001u);

Word loadLittleEndian(const std::uint8_t* bytes) noexcept {
    return static_cast<Word>(bytes[0]) |
           (static_cast<Word>(bytes[1]) << 8) |
           (static_cast<Word>(bytes[2]) << 16) |
           (static_cast<Word>(bytes[3]) << 24);
}

State loadBlock(const Mars::Block& block) noexcept {
    State state{};
    for (std::size_t i = 0; i < state.size(); ++i) {
        state[i] = loadLittleEndian(block.data() + 4 * i);
    }
    return state;
}

Mars::Block storeBlock(const State& state) noexcept {
    Mars::Block block{};
    for (std::size_t i = 0; i < state.size(); ++i) {
        for (unsigned byte = 0; byte < 4; ++byte) {
            block[4 * i + byte] = static_cast<std::uint8_t>(state[i] >> (8 * byte));
        }
    }
    return block;
}

Word s0(Word index) noexcept {
    return sbox[index & 0xffu];
}

Word s1(Word index) noexcept {
    return sbox[256u + (index & 0xffu)];
}

bool validKeySize(std::size_t size) noexcept {
    return size >= 16 && size <= 56 && size % 4 == 0;
}

Word multiplicationMask(Word word) noexcept {
    Word mask = 0;
    // Каждое окно из десяти одинаковых битов отмечает восемь внутренних.
    // Объединение перекрывающихся окон покрывает внутренность длинной серии.
    for (unsigned start = 0; start <= 22; ++start) {
        const Word window = (word >> start) & 0x3ffu;
        if (window == 0 || window == 0x3ffu) {
            mask |= 0x1feu << start;
        }
    }
    return mask & 0x7ffffffcu;  // По спецификации меняются только биты 2–30.
}

Subkeys expandKey(const std::vector<std::uint8_t>& key) {
    if (!validKeySize(key.size())) {
        throw std::invalid_argument("Ключ должен содержать от 16 до 56 байт с шагом 4 байта.");
    }

    // T содержит исходные слова, число этих слов и нули до конца массива.
    std::array<Word, 15> temporary{};
    const std::size_t keyWords = key.size() / 4;
    for (std::size_t i = 0; i < keyWords; ++i) {
        temporary[i] = loadLittleEndian(key.data() + 4 * i);
    }
    temporary[keyWords] = static_cast<Word>(keyWords);

    Subkeys subkeys{};
    for (std::size_t group = 0; group < 4; ++group) {
        // Линейное преобразование и четыре прохода с S-блоком обновляют T на месте.
        for (std::size_t i = 0; i < temporary.size(); ++i) {
            temporary[i] ^= rotateLeft(temporary[(i + 8) % 15] ^ temporary[(i + 13) % 15], 3)
                            ^ static_cast<Word>(4 * i + group);
        }
        for (unsigned pass = 0; pass < 4; ++pass) {
            for (std::size_t i = 0; i < temporary.size(); ++i) {
                const Word previous = temporary[(i + 14) % 15];
                temporary[i] = rotateLeft(temporary[i] + sbox[previous & 0x1ffu], 9);
            }
        }
        for (std::size_t i = 0; i < 10; ++i) {
            subkeys[10 * group + i] = temporary[(4 * i) % 15];
        }
    }

    // Младшие два бита подключа-множителя становятся единицами.
    // Маска разрешает XOR с шаблоном B только внутри длинных серий одинаковых битов.
    for (std::size_t i = 5; i <= 35; i += 2) {
        const Word patternIndex = subkeys[i] & 3u;
        const Word word = subkeys[i] | 3u;
        const Word pattern = rotateLeft(sbox[265u + patternIndex], subkeys[i - 1]);
        subkeys[i] = word ^ (pattern & multiplicationMask(word));
    }
    return subkeys;
}

struct RoundOutput {
    Word left;
    Word middle;
    Word right;
};

RoundOutput eFunction(Word source, Word additionKey, Word multiplicationKey) noexcept {
    // Произведение участвует в XOR и задаёт величины двух зависимых от данных сдвигов.
    Word middle = source + additionKey;
    Word left = sbox[middle & 0x1ffu];
    Word right = rotateLeft(source, 13) * multiplicationKey;
    right = rotateLeft(right, 5);
    middle = rotateLeft(middle, right);
    left ^= right;
    right = rotateLeft(right, 5);
    left = rotateLeft(left ^ right, right);
    return {left, middle, right};
}

void nextRound(State& state) noexcept {
    state = {state[1], state[2], state[3], state[0]};
}

void previousRound(State& state) noexcept {
    state = {state[3], state[0], state[1], state[2]};
}

void forwardMix(State& state) noexcept {
    for (int round = 0; round < 8; ++round) {
        // Четыре байта исходного слова индексируют две половины S-блока.
        const Word source = state[0];
        state[1] ^= s0(source);
        state[1] += s1(source >> 8);
        state[2] += s0(source >> 16);
        state[3] ^= s1(source >> 24);
        state[0] = rotateRight(source, 24);
        if (round % 4 == 0) {
            state[0] += state[3];
        } else if (round % 4 == 1) {
            state[0] += state[1];
        }
        nextRound(state);
    }
}

void encryptCore(State& state, const Subkeys& subkeys) noexcept {
    for (std::size_t round = 0; round < 16; ++round) {
        const auto [left, middle, right] = eFunction(state[0], subkeys[2 * round + 4],
                                                     subkeys[2 * round + 5]);
        state[0] = rotateLeft(state[0], 13);
        state[2] += middle;
        // Во второй половине ядра слова D[1] и D[3] меняются ролями.
        if (round < 8) {
            state[1] += left;
            state[3] ^= right;
        } else {
            state[3] += left;
            state[1] ^= right;
        }
        nextRound(state);
    }
}

void backwardMix(State& state) noexcept {
    for (int round = 0; round < 8; ++round) {
        // Вычитание из исходного слова предшествует обращениям к S-блоку.
        if (round % 4 == 2) {
            state[0] -= state[3];
        } else if (round % 4 == 3) {
            state[0] -= state[1];
        }
        const Word source = state[0];
        state[1] ^= s1(source);
        state[2] -= s0(source >> 24);
        state[3] -= s1(source >> 16);
        state[3] ^= s0(source >> 8);
        state[0] = rotateLeft(source, 24);
        nextRound(state);
    }
}

void undoBackwardMix(State& state) noexcept {
    for (int round = 7; round >= 0; --round) {
        previousRound(state);
        const Word source = rotateRight(state[0], 24);
        state[3] ^= s0(source >> 8);
        state[3] += s1(source >> 16);
        state[2] += s0(source >> 24);
        state[1] ^= s1(source);
        // Для отмены вычитания нужны уже восстановленные слова D[1] и D[3].
        state[0] = source;
        if (round % 4 == 2) {
            state[0] += state[3];
        } else if (round % 4 == 3) {
            state[0] += state[1];
        }
    }
}

void decryptCore(State& state, const Subkeys& subkeys) noexcept {
    for (std::size_t round = 16; round > 0;) {
        --round;
        previousRound(state);
        // Восстановив исходное слово, вычисляем те же L, M и R с той же парой ключей.
        state[0] = rotateRight(state[0], 13);
        const auto [left, middle, right] = eFunction(state[0], subkeys[2 * round + 4],
                                                     subkeys[2 * round + 5]);
        state[2] -= middle;
        if (round < 8) {
            state[1] -= left;
            state[3] ^= right;
        } else {
            state[3] -= left;
            state[1] ^= right;
        }
    }
}

void undoForwardMix(State& state) noexcept {
    for (int round = 7; round >= 0; --round) {
        previousRound(state);
        if (round % 4 == 0) {
            state[0] -= state[3];
        } else if (round % 4 == 1) {
            state[0] -= state[1];
        }
        const Word source = rotateLeft(state[0], 24);
        state[3] ^= s1(source >> 24);
        state[2] -= s0(source >> 16);
        state[1] -= s1(source >> 8);
        state[1] ^= s0(source);
        state[0] = source;
    }
}

unsigned hexDigit(char symbol) {
    if (symbol >= '0' && symbol <= '9') {
        return static_cast<unsigned>(symbol - '0');
    }
    if (symbol >= 'A' && symbol <= 'F') {
        return static_cast<unsigned>(symbol - 'A') + 10;
    }
    if (symbol >= 'a' && symbol <= 'f') {
        return static_cast<unsigned>(symbol - 'a') + 10;
    }
    throw std::invalid_argument("HEX допускает только символы 0–9, A–F и a–f.");
}

void decodeHex(std::string_view hex, std::uint8_t* bytes) {
    for (std::size_t i = 0; i < hex.size() / 2; ++i) {
        const unsigned high = hexDigit(hex[2 * i]);
        const unsigned low = hexDigit(hex[2 * i + 1]);
        bytes[i] = static_cast<std::uint8_t>((high << 4) | low);
    }
}

}  // namespace

Mars::Mars(const std::vector<std::uint8_t>& key) : subkeys_(expandKey(key)) {}

Mars::Block Mars::encryptBlock(const Block& plaintext) const noexcept {
    State state = loadBlock(plaintext);

    // Начальное наложение ключа.
    for (std::size_t i = 0; i < state.size(); ++i) {
        state[i] += subkeys_[i];
    }
    forwardMix(state);
    encryptCore(state, subkeys_);
    backwardMix(state);
    // Финальное наложение ключа.
    for (std::size_t i = 0; i < state.size(); ++i) {
        state[i] -= subkeys_[36 + i];
    }
    return storeBlock(state);
}

Mars::Block Mars::decryptBlock(const Block& ciphertext) const noexcept {
    State state = loadBlock(ciphertext);

    // При расшифровании сначала отменяем финальное вычитание подключей.
    for (std::size_t i = 0; i < state.size(); ++i) {
        state[i] += subkeys_[36 + i];
    }
    undoBackwardMix(state);
    decryptCore(state, subkeys_);
    undoForwardMix(state);
    for (std::size_t i = 0; i < state.size(); ++i) {
        state[i] -= subkeys_[i];
    }
    return storeBlock(state);
}

std::vector<std::uint8_t> parseHexKey(std::string_view hex) {
    if (hex.size() % 2 != 0 || !validKeySize(hex.size() / 2)) {
        throw std::invalid_argument("HEX-ключ должен содержать от 32 до 112 символов с шагом 8.");
    }
    std::vector<std::uint8_t> key(hex.size() / 2);
    decodeHex(hex, key.data());
    return key;
}

Mars::Block parseHexBlock(std::string_view hex) {
    if (hex.size() != 2 * Mars::blockSize) {
        throw std::invalid_argument("HEX-блок должен содержать ровно 32 символа.");
    }
    Mars::Block block{};
    decodeHex(hex, block.data());
    return block;
}

Mars::Block parseTextBlock(std::string_view input) {
    if (input.size() != Mars::blockSize) {
        throw std::invalid_argument("Текст должен занимать ровно 16 байт.");
    }
    Mars::Block block{};
    std::copy(input.begin(), input.end(), block.begin());
    return block;
}

std::string formatHexBlock(const Mars::Block& block) {
    constexpr char digits[] = "0123456789ABCDEF";
    std::string hex(2 * block.size(), '0');
    for (std::size_t i = 0; i < block.size(); ++i) {
        hex[2 * i] = digits[block[i] >> 4];
        hex[2 * i + 1] = digits[block[i] & 0x0fu];
    }
    return hex;
}

}  // namespace mars
