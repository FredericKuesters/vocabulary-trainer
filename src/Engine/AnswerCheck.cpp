#include "Engine/AnswerCheck.h"

#include "Engine/Utf8Text.h"

#include <array>

namespace {

// Case- and space-insensitive base form of a text.
std::u32string baseForm(const std::string& text) {
    return toLowerLatin(collapseSpaces(decodeUtf8(text)));
}

// ---------- German ----------

const std::array<std::u32string, 12> kGermanArticles = {
    U"der", U"die", U"das", U"den", U"dem", U"des",
    U"ein", U"eine", U"einen", U"einem", U"einer", U"eines",
};

// Removes one leading article ("das Haus" -> "Haus"). A lone article stays.
std::u32string withoutGermanArticle(const std::u32string& text) {
    const std::size_t space = text.find(U' ');
    if (space == std::u32string::npos) {
        return text;
    }
    const std::u32string first = text.substr(0, space);
    for (const auto& article : kGermanArticles) {
        if (first == article) {
            return text.substr(space + 1);
        }
    }
    return text;
}

// ä -> ae, ö -> oe, ü -> ue, ß -> ss (expects lowercase input).
std::u32string transliterateGerman(const std::u32string& text) {
    std::u32string result;
    for (char32_t c : text) {
        switch (c) {
            case U'ä': result += U"ae"; break;
            case U'ö': result += U"oe"; break;
            case U'ü': result += U"ue"; break;
            case U'ß': result += U"ss"; break;
            default: result.push_back(c);
        }
    }
    return result;
}

std::u32string germanKey(const std::string& text) {
    return transliterateGerman(withoutGermanArticle(baseForm(text)));
}

// ---------- Spanish ----------

// á/à/â -> a, é -> e, í -> i, ó -> o, ú/ü -> u, ñ -> n (expects lowercase input).
std::u32string withoutSpanishAccents(const std::u32string& text) {
    std::u32string result = text;
    for (char32_t& c : result) {
        switch (c) {
            case U'á': case U'à': case U'â': c = U'a'; break;
            case U'é': case U'è': case U'ê': c = U'e'; break;
            case U'í': case U'ì': case U'î': c = U'i'; break;
            case U'ó': case U'ò': case U'ô': c = U'o'; break;
            case U'ú': case U'ù': case U'û': case U'ü': c = U'u'; break;
            case U'ñ': c = U'n'; break;
            default: break;
        }
    }
    return result;
}

AnswerResult checkGerman(const std::string& input, const std::string& alternative) {
    return germanKey(input) == germanKey(alternative) ? AnswerResult::Correct : AnswerResult::Wrong;
}

AnswerResult checkSpanish(const std::string& input, const std::string& alternative) {
    const std::u32string given = baseForm(input);
    const std::u32string wanted = baseForm(alternative);
    if (given == wanted) {
        return AnswerResult::Correct;
    }
    if (withoutSpanishAccents(given) == withoutSpanishAccents(wanted)) {
        return AnswerResult::AlmostCorrect;
    }
    return AnswerResult::Wrong;
}

int rank(AnswerResult result) {
    switch (result) {
        case AnswerResult::Correct: return 2;
        case AnswerResult::AlmostCorrect: return 1;
        default: return 0;
    }
}

} // namespace

std::vector<std::string> splitAlternatives(const std::string& field) {
    const std::string separator = " | ";
    std::vector<std::string> alternatives;
    std::size_t start = 0;
    while (start <= field.size()) {
        std::size_t end = field.find(separator, start);
        if (end == std::string::npos) end = field.size();
        const std::string part = encodeUtf8(collapseSpaces(decodeUtf8(field.substr(start, end - start))));
        if (!part.empty()) {
            alternatives.push_back(part);
        }
        start = end + separator.size();
    }
    return alternatives;
}

AnswerResult checkAnswer(const std::string& input, const std::string& expected, AnswerLanguage language) {
    if (baseForm(input).empty()) {
        return AnswerResult::Wrong;
    }
    AnswerResult best = AnswerResult::Wrong;
    for (const std::string& alternative : splitAlternatives(expected)) {
        const AnswerResult result = language == AnswerLanguage::German ? checkGerman(input, alternative)
                                                                        : checkSpanish(input, alternative);
        if (rank(result) > rank(best)) {
            best = result;
        }
    }
    return best;
}
