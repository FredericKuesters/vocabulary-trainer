#include "Presentation/ConsoleInput.h"

#include <cctype>
#include <charconv>

namespace {

std::string trim(const std::string& text) {
    const auto isSpace = [](unsigned char c) { return std::isspace(c) != 0; };
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && isSpace(text[begin])) ++begin;
    while (end > begin && isSpace(text[end - 1])) --end;
    return text.substr(begin, end - begin);
}

bool isDigitsOnly(const std::string& text) {
    if (text.empty()) return false;
    for (unsigned char c : text) {
        if (!std::isdigit(c)) return false;
    }
    return true;
}

} // namespace

std::string trimmed(const std::string& text) {
    return trim(text);
}

std::optional<int> parseNumber(const std::string& text) {
    const std::string trimmed = trim(text);
    if (!isDigitsOnly(trimmed)) {
        return std::nullopt;
    }
    int number = 0;
    const char* end = trimmed.data() + trimmed.size();
    const auto [position, error] = std::from_chars(trimmed.data(), end, number);
    if (error != std::errc() || position != end) {
        return std::nullopt;  // e.g. too large for int
    }
    return number;
}

std::optional<std::string> readMenuText(std::istream& in) {
    std::string line;
    if (!std::getline(in, line)) {
        return std::nullopt;
    }
    return trim(line);
}

std::optional<std::string> readInputLine(std::istream& in) {
    std::string line;
    if (!std::getline(in, line)) {
        return std::nullopt;
    }
    return line;
}

std::optional<std::size_t> parseChoice(const std::string& text, std::size_t count) {
    const std::string digits = trimmed(text);
    if (digits.size() > 2) return std::nullopt;  // 1-99 is enough for any choice
    const std::optional<int> number = parseNumber(digits);
    if (!number || *number < 1 || static_cast<std::size_t>(*number) > count) return std::nullopt;
    return static_cast<std::size_t>(*number);
}
