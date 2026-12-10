#include "Presentation/Navigation.h"

#include "Presentation/ConsoleInput.h"

#include <cctype>

namespace {

struct Shortcut {
    char key;
    Jump jump;
    const char* label;
};

// Order of this table is the order in the jump bar.
constexpr Shortcut kShortcuts[] = {
    {'q', Jump::Quit, "Quit"},
    {'m', Jump::MainMenu, "Main menu"},
    {'l', Jump::Level, "Level"},
    {'c', Jump::Chapter, "Chapter"},
};

} // namespace

std::optional<Jump> parseJump(const std::string& text) {
    const std::string key = trimmed(text);
    if (key.size() != 1) {
        return std::nullopt;
    }
    const char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(key[0])));
    for (const Shortcut& shortcut : kShortcuts) {
        if (shortcut.key == lower) return shortcut.jump;
    }
    return std::nullopt;
}

std::optional<Jump> parseQuizJump(const std::string& text) {
    const std::string key = trimmed(text);
    if (key.size() != 2 || key[0] != kQuizPrefix) {
        return std::nullopt;
    }
    return parseJump(key.substr(1));
}

std::string jumpBar(const std::string& prefix) {
    std::string bar;
    for (const Shortcut& shortcut : kShortcuts) {
        if (!bar.empty()) bar += "  ";
        bar += "[" + prefix + shortcut.key + "] " + shortcut.label;
    }
    return bar;
}

MenuChoice readMenuChoice(std::istream& in, std::ostream& out) {
    while (true) {
        const std::optional<std::string> line = readMenuText(in);
        if (!line) {
            return {Jump::Quit, 0};
        }
        if (const std::optional<int> number = parseNumber(*line)) {
            return {Jump::None, *number};
        }
        if (const std::optional<Jump> jump = parseJump(*line)) {
            return {*jump, 0};
        }
        out << "[Error] Invalid input! Please enter a number or q, m, l, c: ";
    }
}
