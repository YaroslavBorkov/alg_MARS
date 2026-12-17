#include "mars.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <windows.h>
#endif

bool runMarsTests(std::ostream& out);

namespace {

bool readLine(std::string& line) {
    std::cout.flush();

#ifdef _WIN32
    // У настоящей консоли читаем UTF-16, при перенаправлении берём байты из stdin.
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(input, &mode)) {
        std::wstring wideLine;
        wchar_t buffer[256];
        do {
            DWORD count = 0;
            if (!ReadConsoleW(input, buffer, 256, &count, nullptr) || count == 0) {
                return false;
            }
            wideLine.append(buffer, count);
        } while (wideLine.back() != L'\n');

        wideLine.pop_back();
        if (!wideLine.empty() && wideLine.back() == L'\r') {
            wideLine.pop_back();
        }
        if (wideLine == L"\x1a") {  // Ctrl+Z в консоли Windows.
            return false;
        }

        if (wideLine.empty()) {
            line.clear();
            return true;
        }
        const int length = static_cast<int>(wideLine.size());
        const int utf8Length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
                                                   wideLine.data(), length, nullptr, 0,
                                                   nullptr, nullptr);
        if (utf8Length == 0) {
            throw std::invalid_argument("Строку консоли не удалось преобразовать в UTF-8.");
        }
        line.resize(static_cast<std::size_t>(utf8Length));
        if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wideLine.data(), length,
                                line.data(), utf8Length, nullptr, nullptr) == 0) {
            throw std::invalid_argument("Строку консоли не удалось преобразовать в UTF-8.");
        }
        return true;
    }
#endif

    if (!std::getline(std::cin, line)) {
        return false;
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();  // Поддержка CRLF в перенаправленном вводе.
    }
    return true;
}

bool isPrintableUtf8(const mars::Mars::Block& block) {
    for (std::size_t i = 0; i < block.size();) {
        const std::uint8_t first = block[i++];
        std::uint32_t codePoint = first;
        std::uint32_t minimum = 0;
        std::size_t remaining = 0;

        if (first >= 0xc2u && first <= 0xdfu) {
            codePoint = first & 0x1fu;
            minimum = 0x80u;
            remaining = 1;
        } else if (first >= 0xe0u && first <= 0xefu) {
            codePoint = first & 0x0fu;
            minimum = 0x800u;
            remaining = 2;
        } else if (first >= 0xf0u && first <= 0xf4u) {
            codePoint = first & 0x07u;
            minimum = 0x10000u;
            remaining = 3;
        } else if (first >= 0x80u) {
            return false;
        }

        if (remaining > block.size() - i) {
            return false;
        }
        for (std::size_t byte = 0; byte < remaining; ++byte) {
            const std::uint8_t next = block[i++];
            if ((next & 0xc0u) != 0x80u) {
                return false;
            }
            codePoint = (codePoint << 6) | (next & 0x3fu);
        }

        // Отбрасываем недопустимые кодовые точки и управляющие символы C0/C1.
        if (codePoint < minimum || codePoint > 0x10ffffu ||
            (codePoint >= 0xd800u && codePoint <= 0xdfffu) ||
            codePoint < 0x20u || (codePoint >= 0x7fu && codePoint <= 0x9fu)) {
            return false;
        }
    }
    return true;
}

bool processBlock(bool encrypt) {
    std::cout << "Введите ключ в HEX (32–112 символов, длина кратна 8).\n> ";
    std::string line;
    if (!readLine(line)) {
        return false;
    }
    const mars::Mars cipher(mars::parseHexKey(line));

    bool textInput = false;
    if (encrypt) {
        std::cout << "Выберите формат блока (1 — HEX, 2 — текст UTF-8).\n> ";
        if (!readLine(line)) {
            return false;
        }
        if (line != "1" && line != "2") {
            throw std::invalid_argument("Выберите формат 1 или 2.");
        }
        textInput = line == "2";
    }

    if (textInput) {
        std::cout << "Введите текст длиной ровно 16 байт.\n> ";
    } else {
        std::cout << "Введите блок в HEX (32 символа).\n> ";
    }
    if (!readLine(line)) {
        return false;
    }
    const auto block = textInput ? mars::parseTextBlock(line) : mars::parseHexBlock(line);
    const auto result = encrypt ? cipher.encryptBlock(block) : cipher.decryptBlock(block);

    std::cout << "HEX = " << mars::formatHexBlock(result) << '\n';
    if (!encrypt && isPrintableUtf8(result)) {
        std::cout << "Текст = ";
        std::cout.write(reinterpret_cast<const char*>(result.data()),
                        static_cast<std::streamsize>(result.size()));
        std::cout << '\n';
    }
    return true;
}

int runMenu() {
    for (;;) {
        std::cout << "\n1. Зашифровать блок\n"
                     "2. Расшифровать блок\n"
                     "3. Запустить тестирование\n"
                     "4. Выйти\n> ";
        std::string option;
        try {
            if (!readLine(option) || option == "4") {
                return 0;
            }
            if (option == "1" || option == "2") {
                if (!processBlock(option == "1")) {
                    return 0;
                }
            } else if (option == "3") {
                runMarsTests(std::cout);
            } else {
                std::cout << "Выберите пункт меню от 1 до 4.\n";
            }
        } catch (const std::invalid_argument& error) {
            std::cout << error.what() << '\n';
        }
    }
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    DWORD consoleMode = 0;
    unsigned previousCodePage = 0;
    if (GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &consoleMode)) {
        previousCodePage = GetConsoleOutputCP();
        SetConsoleOutputCP(CP_UTF8);
    }
#endif

    int status = 0;
    if (argc == 1) {
        status = runMenu();
    } else if (argc == 2 && std::string_view(argv[1]) == "--test") {
        status = runMarsTests(std::cout) ? 0 : 1;
    } else {
        std::cerr << "Вызов программы — mars [--test]\n";
        status = 2;
    }

#ifdef _WIN32
    if (previousCodePage != 0) {
        std::cout.flush();
        std::cerr.flush();
        SetConsoleOutputCP(previousCodePage);
    }
#endif
    return status;
}
