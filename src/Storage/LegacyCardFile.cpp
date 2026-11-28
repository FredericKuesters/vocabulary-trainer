#include "Storage/LegacyCardFile.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace {

constexpr char kSeparator = '#';

// Cuts off the field to the right of the last separator. Without a separator nothing changes.
bool cutLastField(std::string& line, std::string& field) {
    const std::size_t position = line.rfind(kSeparator);
    if (position == std::string::npos) {
        return false;
    }
    field = line.substr(position + 1);
    line = line.substr(0, position);
    return true;
}

int parseBox(const std::string& text) {
    try {
        return std::stoi(text);
    } catch (const std::exception&) {
        return 1;
    }
}

} // namespace

Card parseLegacyLine(std::string line) {
    Card card;

    // Old lines with 4 fields get a placeholder sentence.
    if (std::count(line.begin(), line.end(), kSeparator) == 3) {
        line += kSeparator + kNoExampleSentence;
    }

    cutLastField(line, card.exampleSentence);

    std::string boxText;
    if (cutLastField(line, boxText)) {
        card.box = parseBox(boxText);
    }

    cutLastField(line, card.hint);

    // Remainder: foreignWord#translation
    if (cutLastField(line, card.translation)) {
        card.foreignWord = line;
    }
    return card;
}

std::string formatLegacyLine(const Card& card) {
    return card.foreignWord + kSeparator + card.translation + kSeparator + card.hint + kSeparator +
           std::to_string(card.box) + kSeparator + card.exampleSentence;
}

bool loadLegacyFile(const std::string& fileName, std::vector<Card>& cards) {
    std::ifstream file(fileName);
    if (!file.is_open()) {
        return false;
    }
    cards.clear();
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) {
            cards.push_back(parseLegacyLine(line));
        }
    }
    return true;
}

bool saveLegacyFile(const std::vector<Card>& cards, const std::string& fileName) {
    std::ofstream file(fileName);
    if (!file.is_open()) {
        return false;
    }
    for (const auto& card : cards) {
        file << formatLegacyLine(card) << "\n";
    }
    return true;
}

std::vector<std::string> findLanguageFiles(const std::filesystem::path& folder) {
    std::vector<std::string> files;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        const auto& path = entry.path();
        if (entry.is_regular_file() && path.extension() == ".txt" && path.stem() != "CMakeCache") {
            files.push_back(path.filename().string());
        }
    }
    return files;
}

bool createEmptyLanguageFile(const std::string& fileName) {
    std::ofstream file(fileName);
    return file.is_open();
}
