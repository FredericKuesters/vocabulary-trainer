#include "Engine/AnswerCheck.h"

#include "Engine/Utf8Text.h"

namespace {

// Case- and space-insensitive base form of a text.
std::u32string baseForm(const std::string& text) {
    return toLowerLatin(collapseSpaces(decodeUtf8(text)));
}

// Replaces every character listed in `pairs` (lowercased first character -> replacement).
std::u32string replaceCharacters(const std::u32string& text,
                                 const std::vector<std::pair<std::string, std::string>>& pairs) {
    std::u32string result;
    for (char32_t c : text) {
        bool replaced = false;
        for (const auto& [from, to] : pairs) {
            if (baseForm(from) == std::u32string(1, c)) {
                result += baseForm(to);
                replaced = true;
                break;
            }
        }
        if (!replaced) result.push_back(c);
    }
    return result;
}

// Removes one leading article ("das Haus" -> "haus"). A lone article stays.
std::u32string withoutArticle(const std::u32string& text, const LanguageProfile& language) {
    const std::size_t space = text.find(U' ');
    if (space == std::u32string::npos) {
        return text;
    }
    const std::u32string first = text.substr(0, space);
    for (const std::string& article : language.articles) {
        if (first == baseForm(article)) {
            return text.substr(space + 1);
        }
    }
    return text;
}

// Form used for "correct": base form, article rule and spellings applied.
std::u32string comparisonKey(const std::string& text, const LanguageProfile& language) {
    std::u32string key = baseForm(text);
    if (language.answerArticle == ArticleRule::Optional) {
        key = withoutArticle(key, language);
    }
    return replaceCharacters(key, language.spellings);
}

AnswerResult compare(const std::string& input, const std::string& alternative, const LanguageProfile& language) {
    const std::u32string given = comparisonKey(input, language);
    const std::u32string wanted = comparisonKey(alternative, language);
    if (given == wanted) {
        return AnswerResult::Correct;
    }
    if (replaceCharacters(given, language.accents) == replaceCharacters(wanted, language.accents)) {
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

std::string comparisonForm(const std::string& text, const LanguageProfile& language) {
    return encodeUtf8(comparisonKey(text, language));
}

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

AnswerResult checkAnswer(const std::string& input, const std::string& expected, const LanguageProfile& language) {
    if (baseForm(input).empty()) {
        return AnswerResult::Wrong;
    }
    AnswerResult best = AnswerResult::Wrong;
    for (const std::string& alternative : splitAlternatives(expected)) {
        const AnswerResult result = compare(input, alternative, language);
        if (rank(result) > rank(best)) {
            best = result;
        }
    }
    return best;
}
