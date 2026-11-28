#include "Engine/MyWords.h"

#include <algorithm>
#include <charconv>
#include <cctype>

std::optional<int> customIdNumber(const std::string& id) {
    if (id.rfind(kCustomIdPrefix, 0) != 0) {
        return std::nullopt;
    }
    const std::string digits = id.substr(kCustomIdPrefix.size());
    if (digits.empty() || !std::all_of(digits.begin(), digits.end(), [](unsigned char c) { return std::isdigit(c); })) {
        return std::nullopt;
    }
    int number = 0;
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), number);
    if (error != std::errc() || end != digits.data() + digits.size()) {
        return std::nullopt;
    }
    return number;
}

std::string nextCustomId(const std::vector<MyWord>& words) {
    int highest = 0;
    for (const MyWord& word : words) {
        highest = std::max(highest, customIdNumber(word.id).value_or(0));
    }
    std::string number = std::to_string(highest + 1);
    if (number.size() < 4) {
        number.insert(0, 4 - number.size(), '0');
    }
    return kCustomIdPrefix + number;
}

std::optional<std::size_t> findMyWord(const std::vector<MyWord>& words, const std::string& id) {
    for (std::size_t i = 0; i < words.size(); ++i) {
        if (words[i].id == id) {
            return i;
        }
    }
    return std::nullopt;
}

bool removeMyWord(std::vector<MyWord>& words, const std::string& id) {
    const std::optional<std::size_t> position = findMyWord(words, id);
    if (!position) {
        return false;
    }
    words.erase(words.begin() + static_cast<std::ptrdiff_t>(*position));
    return true;
}
