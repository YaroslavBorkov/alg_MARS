#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace mars {

class Mars {
public:
    static constexpr std::size_t blockSize = 16;
    using Block = std::array<std::uint8_t, blockSize>;

    // Ключ занимает от 16 до 56 байт и состоит из целых 32-битных слов.
    // При недопустимой длине конструктор выбрасывает std::invalid_argument.
    explicit Mars(const std::vector<std::uint8_t>& key);

    Block encryptBlock(const Block& plaintext) const noexcept;
    Block decryptBlock(const Block& ciphertext) const noexcept;

private:
    std::array<std::uint32_t, 40> subkeys_{};
};

// Преобразования для консольного ввода и тестов. Ошибка ввода — std::invalid_argument.
std::vector<std::uint8_t> parseHexKey(std::string_view hex);
Mars::Block parseHexBlock(std::string_view hex);
Mars::Block parseTextBlock(std::string_view input);
std::string formatHexBlock(const Mars::Block& block);

}  // namespace mars
