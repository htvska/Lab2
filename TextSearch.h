
#ifndef TEXT_SEARCH_H
#define TEXT_SEARCH_H

#include <cstddef>
#include <iosfwd>
#include <string>

namespace TextSearch {
    // Выводит предложения, где встречается слово
    // Возвращает количество найденных предложений.
    std::size_t printSentencesWithWord(const std::string& filePath,
        const std::string& word,
        std::ostream& out);
}

#endif
