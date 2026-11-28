#include "Presentation/MyWordsDialogs.h"

#include "Presentation/ConsoleInput.h"

#include <cctype>

namespace {

struct FieldSpec {
    std::string label;
    bool required;
};

FieldSpec fieldSpec(int choice, const LanguageNames& names) {
    switch (choice) {
        case 1: return {names.target + " word", true};
        case 2: return {names.native + " word", true};
        case 3: return {"Hint (" + names.native + ", must not reveal the answer)", false};
        case 4: return {names.target + " example sentence", false};
        default: return {names.native + " example sentence", false};
    }
}

std::string* fieldOf(MyWord& word, int choice) {
    switch (choice) {
        case 1: return &word.targetWord;
        case 2: return &word.nativeWord;
        case 3: return &word.hint;
        case 4: return &word.targetExample;
        case 5: return &word.nativeExample;
        default: return nullptr;
    }
}

// Asks for one field until the value is acceptable. Returns nothing at end of input.
std::optional<std::string> readField(const FieldSpec& spec, std::istream& in, std::ostream& out) {
    while (true) {
        out << spec.label << (spec.required ? "" : " (optional)") << ": ";
        const std::optional<std::string> raw = readInputLine(in);
        if (!raw) return std::nullopt;
        if (raw->find('\t') != std::string::npos) {
            out << "[Error] Tabs are not allowed. Please try again.\n";
            continue;
        }
        const std::string value = trimmed(*raw);
        if (spec.required && value.empty()) {
            out << "[Error] This field must not be empty.\n";
            continue;
        }
        return value;
    }
}

std::string lowercaseAscii(std::string text) {
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

} // namespace

std::optional<MyWord> readNewMyWord(const std::string& id, const LanguageNames& names,
                                    std::istream& in, std::ostream& out) {
    MyWord word;
    word.id = id;
    for (int choice = 1; choice <= 5; ++choice) {
        const std::optional<std::string> value = readField(fieldSpec(choice, names), in, out);
        if (!value) return std::nullopt;
        *fieldOf(word, choice) = *value;
    }
    return word;
}

FieldEdit editMyWordField(MyWord& word, int choice, const LanguageNames& names,
                          std::istream& in, std::ostream& out) {
    std::string* field = fieldOf(word, choice);
    if (field == nullptr) {
        out << "[Error] Invalid choice!\n";
        return FieldEdit::InvalidChoice;
    }
    out << "Current: " << (field->empty() ? "(empty)" : *field) << "\n";
    const std::optional<std::string> value = readField(fieldSpec(choice, names), in, out);
    if (!value) return FieldEdit::Cancelled;
    *field = *value;
    out << "[Info] Updated.\n";
    return FieldEdit::Changed;
}

std::optional<bool> askYesNo(const std::string& question, std::istream& in, std::ostream& out) {
    while (true) {
        out << question << " (y/n): ";
        const std::optional<std::string> answer = readMenuText(in);
        if (!answer) return std::nullopt;
        const std::string lower = lowercaseAscii(*answer);
        if (lower == "y" || lower == "yes") return true;
        if (lower == "n" || lower == "no") return false;
        out << "[Error] Please answer y or n.\n";
    }
}
