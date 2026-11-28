#include "Presentation/ConsoleInput.h"

#include "Engine/Leitner.h"

#include <cctype>
#include <charconv>
#include <utility>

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

int readMenuNumber(std::istream& in, std::ostream& out) {
    while (true) {
        const std::optional<std::string> line = readMenuText(in);
        if (!line) {
            return kInputClosed;
        }
        if (const std::optional<int> number = parseNumber(*line)) {
            return *number;
        }
        out << "[Error] Invalid input! Please enter a number: ";
    }
}

std::optional<std::string> readInputLine(std::istream& in) {
    std::string line;
    if (!std::getline(in, line)) {
        return std::nullopt;
    }
    return line;
}

std::optional<Card> readNewCard(std::istream& in, std::ostream& out) {
    Card card;
    const std::pair<const char*, std::string*> fields[] = {
        {"Foreign word: ", &card.foreignWord},
        {"German translation: ", &card.translation},
        {"Grammar hint: ", &card.hint},
        {"Example sentence: ", &card.exampleSentence},
    };
    for (const auto& [prompt, field] : fields) {
        out << prompt;
        const std::optional<std::string> line = readInputLine(in);
        if (!line) {
            return std::nullopt;
        }
        *field = *line;
    }
    card.box = kStartBox;
    return card;
}
