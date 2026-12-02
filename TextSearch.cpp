
#include "TextSearch.h"

#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {
    // Некорректные последовательности не игнорируются, а вызывают исключение.
    std::uint32_t readUtf8Char(const std::string& text, std::size_t& position) {
        const unsigned char first = static_cast<unsigned char>(text[position++]);
        if (first < 0x80u) return first;

        int trailing = 0;
        std::uint32_t code = 0;
        if ((first & 0xE0u) == 0xC0u) {
            trailing = 1; code = first & 0x1Fu;
        }
        else if ((first & 0xF0u) == 0xE0u) {
            trailing = 2; code = first & 0x0Fu;
        }
        else if ((first & 0xF8u) == 0xF0u) {
            trailing = 3; code = first & 0x07u;
        }
        else {
            throw std::runtime_error("Обнаружен некорректный символ UTF-8.");
        }

        if (position + static_cast<std::size_t>(trailing) > text.size()) {
            throw std::runtime_error("Обнаружена незавершенная последовательность UTF-8.");
        }
        for (int i = 0; i < trailing; ++i) {
            const unsigned char next = static_cast<unsigned char>(text[position++]);
            if ((next & 0xC0u) != 0x80u) {
                throw std::runtime_error("Обнаружен некорректный символ UTF-8.");
            }
            code = (code << 6) | (next & 0x3Fu);
        }
        if ((trailing == 1 && code < 0x80u) ||
            (trailing == 2 && code < 0x800u) ||
            (trailing == 3 && code < 0x10000u) ||
            (code >= 0xD800u && code <= 0xDFFFu) || code > 0x10FFFFu) {
            throw std::runtime_error("Некорректная кодировка: ожидается UTF-8.");
        }
        return code;
    }

    std::uint32_t toLower(std::uint32_t code) {
        if (code >= 'A' && code <= 'Z') return code + ('a' - 'A');
        if (code >= 0x0410u && code <= 0x042Fu) return code + 0x20u; // А–Я
        if (code >= 0x0400u && code <= 0x040Fu) return code + 0x50u; // Ё, І и др.
        return code;
    }

    bool isWordChar(std::uint32_t code) {
        return (code >= 'a' && code <= 'z') ||
            (code >= 'A' && code <= 'Z') ||
            (code >= '0' && code <= '9') || code == '_' ||
            (code >= 0x00C0u && code <= 0x024Fu) ||
            (code >= 0x0400u && code <= 0x052Fu);
    }

    void appendUtf8(std::string& result, std::uint32_t code) {
        if (code <= 0x7Fu) {
            result.push_back(static_cast<char>(code));
        }
        else if (code <= 0x7FFu) {
            result.push_back(static_cast<char>(0xC0u | (code >> 6)));
            result.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
        }
        else if (code <= 0xFFFFu) {
            result.push_back(static_cast<char>(0xE0u | (code >> 12)));
            result.push_back(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
            result.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
        }
        else {
            result.push_back(static_cast<char>(0xF0u | (code >> 18)));
            result.push_back(static_cast<char>(0x80u | ((code >> 12) & 0x3Fu)));
            result.push_back(static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)));
            result.push_back(static_cast<char>(0x80u | (code & 0x3Fu)));
        }
    }

    std::string normalizeSearchWord(const std::string& word) {
        if (word.empty()) {
            throw std::invalid_argument("Слово для поиска не может быть пустым.");
        }
        std::string normalized;
        std::size_t pos = 0;
        while (pos < word.size()) {
            const std::uint32_t code = readUtf8Char(word, pos);
            if (!isWordChar(code)) {
                throw std::invalid_argument(
                    "Введите одно слово без пробелов и знаков препинания.");
            }
            appendUtf8(normalized, toLower(code));
        }
        return normalized;
    }

    bool containsWholeWord(const std::string& sentence, const std::string& normalized) {
        std::string token;
        std::size_t pos = 0;
        while (pos < sentence.size()) {
            const std::uint32_t code = readUtf8Char(sentence, pos);
            if (isWordChar(code)) {
                appendUtf8(token, toLower(code));
            }
            else if (!token.empty()) {
                if (token == normalized) return true;
                token.clear();
            }
        }
        return !token.empty() && token == normalized;
    }

    std::string trimSpace(const std::string& text) {
        std::size_t start = 0;
        std::size_t finish = text.size();
        while (start < finish &&
            std::isspace(static_cast<unsigned char>(text[start])) != 0) {
            ++start;
        }
        while (finish > start &&
            std::isspace(static_cast<unsigned char>(text[finish - 1])) != 0) {
            --finish;
        }
        return text.substr(start, finish - start);
    }
}

namespace TextSearch {
    std::size_t printSentencesWithWord(const std::string& filePath,
        const std::string& word,
        std::ostream& out) {
        const std::string normalized = normalizeSearchWord(word);


#if defined(__cpp_char8_t)
        const std::filesystem::path path(
            std::u8string(filePath.begin(), filePath.end()));
#else
        const std::filesystem::path path = std::filesystem::u8path(filePath);
#endif

        std::ifstream file(path, std::ios::binary);

        if (!file) {
            throw std::runtime_error("Не удалось открыть файл: " + filePath);
        }

        // Файловый поток -> строковый поток -> отдельные предложения.
        std::ostringstream contents;
        contents << file.rdbuf();
        if (file.bad() || contents.bad()) {
            throw std::runtime_error("Ошибка чтения текстового файла.");
        }
        std::istringstream textStream(contents.str());

        std::size_t found = 0;
        std::string sentence;
        char symbol = '\0';
        while (textStream.get(symbol)) {
            sentence.push_back(symbol);
            if (symbol == '.' || symbol == '!' || symbol == '?') {
                const std::string candidate = trimSpace(sentence);
                if (containsWholeWord(candidate, normalized)) {
                    out << candidate << '\n';
                    ++found;
                }
                sentence.clear();
            }
        }

        // Последняя строка файла может не заканчиваться точкой.
        const std::string lastSentence = trimSpace(sentence);
        if (!lastSentence.empty() && containsWholeWord(lastSentence, normalized)) {
            out << lastSentence << '\n';
            ++found;
        }
        if (found == 0) {
            out << "Предложения с указанным словом не найдены.\n";
        }
        return found;
    }
}
