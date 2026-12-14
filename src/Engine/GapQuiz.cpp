#include "Engine/GapQuiz.h"

#include "Engine/LevelRound.h"
#include "Engine/Utf8Text.h"

#include <algorithm>

namespace {

// The one gap of a usable sentence, or nothing.
std::optional<GapText> oneGapText(const std::string& sentence) {
    GapParseResult parsed = parseGapText(sentence);
    if (!parsed.ok || gapCount(parsed.text) != 1) return std::nullopt;
    return std::move(parsed.text);
}

const GapSegment& theGap(const GapText& text) {
    return *std::find_if(text.segments.begin(), text.segments.end(), [](const GapSegment& s) { return s.isGap; });
}

// The alternatives of a word list entry without their leading article: "la casa | el hogar" -> casa, hogar.
std::vector<std::string> baseForms(const std::string& word, const LanguageProfile& language) {
    std::vector<std::string> forms;
    for (const std::string& alternative : splitAlternatives(word)) {
        const auto space = alternative.find(' ');
        const bool article = space != std::string::npos &&
                             std::find(language.articles.begin(), language.articles.end(), alternative.substr(0, space)) !=
                                 language.articles.end();
        forms.push_back(article ? alternative.substr(space + 1) : alternative);
    }
    return forms;
}

std::string lowerText(const std::string& text) {
    return encodeUtf8(toLowerLatin(decodeUtf8(text)));
}

bool isArticle(const std::string& word, const LanguageProfile& language) {
    const std::string lower = lowerText(word);
    return std::any_of(language.articles.begin(), language.articles.end(),
                       [&lower](const std::string& article) { return lowerText(article) == lower; });
}

// The article of a word list entry ("la cerveza | la birra" -> "la"), or "" for words without one.
std::string dictionaryArticle(const std::string& word, const LanguageProfile& language) {
    const std::vector<std::string> alternatives = splitAlternatives(word);
    if (alternatives.empty()) return "";
    const auto space = alternatives.front().find(' ');
    if (space == std::string::npos) return "";
    const std::string head = alternatives.front().substr(0, space);
    return isArticle(head, language) ? lowerText(head) : "";
}

// The article written directly before the gap ("Una {cerveza}" -> "una"), or "" if there is none.
std::string articleBeforeGap(const GapText& text, const LanguageProfile& language) {
    for (std::size_t i = 1; i < text.segments.size(); ++i) {
        if (!text.segments[i].isGap) continue;
        const std::string& before = text.segments[i - 1].text;
        if (before.empty() || before.back() != ' ') return "";  // gap inside a word
        std::u32string letters = decodeUtf8(before);
        while (!letters.empty() && letters.back() == U' ') letters.pop_back();
        const auto start = letters.find_last_of(U" \u00BF\u00A1(\"");  // space, ¿, ¡, (, "
        const std::string word = encodeUtf8(start == std::u32string::npos ? letters : letters.substr(start + 1));
        return isArticle(word, language) ? lowerText(word) : "";
    }
    return "";
}

bool startsWithArticle(const std::string& word, const LanguageProfile& language) {
    const std::vector<std::string> alternatives = splitAlternatives(word);
    const std::string first = alternatives.empty() ? "" : alternatives.front();
    const auto space = first.find(' ');
    if (space == std::string::npos) return false;
    const std::string head = first.substr(0, space);
    return std::find(language.articles.begin(), language.articles.end(), head) != language.articles.end();
}

std::size_t wordCount(const std::string& text) {
    std::size_t count = 0;
    bool inWord = false;
    for (char c : text) {
        const bool space = c == ' ';
        if (!space && !inWord) ++count;
        inWord = !space;
    }
    return count;
}

// Upper case for a-z and the Latin-1 letters U+00E0-U+00FE (except U+00F7).
char32_t upperLatin(char32_t c) {
    if (c >= U'a' && c <= U'z') return c - 32;
    if (c >= 0xE0 && c <= 0xFE && c != 0xF7) return c - 32;
    return c;
}

bool isUpperLatin(char32_t c) {
    return upperLatin(c) == c && toLowerLatin(std::u32string(1, c))[0] != c;
}

// Writes the first letter of `word` in the case of the first letter of `model`.
std::string firstLetterLike(const std::string& word, const std::string& model) {
    std::u32string letters = decodeUtf8(word);
    const std::u32string modelLetters = decodeUtf8(model);
    if (letters.empty() || modelLetters.empty()) return word;
    const bool upper = isUpperLatin(modelLetters[0]);
    letters[0] = upper ? upperLatin(letters[0]) : toLowerLatin(std::u32string(1, letters[0]))[0];
    return encodeUtf8(letters);
}

bool isAccepted(const std::string& candidate, const std::vector<std::string>& accepted, const LanguageProfile& language) {
    const std::string form = comparisonForm(candidate, language);
    return std::any_of(accepted.begin(), accepted.end(),
                       [&](const std::string& answer) { return comparisonForm(answer, language) == form; });
}

// True if the gap holds another form than the word list entry (e.g. "Soy" for "ser").
bool isInflected(const std::string& gapForm, const std::string& word, const LanguageProfile& language) {
    return !isAccepted(gapForm, baseForms(word, language), language);
}

struct Candidate {
    std::string text;
    int score = 0;  // higher = more like the answer
};

std::string joined(const std::vector<std::string>& answers) {
    std::string result;
    for (const std::string& answer : answers) result += (result.empty() ? "" : " | ") + answer;
    return result;
}

} // namespace

GapMode gapModeForBox(int box) {
    return box <= kLastChoiceBox ? GapMode::Choice : GapMode::Typing;
}

std::string gapProgressKey(const std::string& target) {
    return target + "_gap";
}

std::vector<std::string> gapSentencePool(const Term& targetTerm) {
    std::vector<std::string> pool{targetTerm.exampleSentence};
    pool.insert(pool.end(), targetTerm.extraGapSentences.begin(), targetTerm.extraGapSentences.end());
    return pool;
}

std::vector<std::string> gapDistractors(const LevelChapter& chapter, std::size_t position, const GapText& sentence,
                                        const std::vector<std::string>& accepted, const LanguageProfile& target,
                                        std::mt19937& random) {
    const Term& asked = chapter.targetTerms.at(position);
    const bool askedIsNoun = startsWithArticle(asked.word, target);
    const std::string& answer = accepted.front();
    const bool askedIsInflected = isInflected(answer, asked.word, target);
    // An article before the gap shows gender and number: then words with the same word list
    // article (gender) and the same form (number: base form or not) come first.
    const bool articleShown = !articleBeforeGap(sentence, target).empty();
    const std::string askedArticle = dictionaryArticle(asked.word, target);

    std::vector<Candidate> candidates;
    std::vector<std::string> seen = accepted;
    for (std::size_t i = 0; i < chapter.targetTerms.size(); ++i) {
        if (i == position) continue;
        const std::optional<GapText> text = oneGapText(chapter.targetTerms[i].exampleSentence);
        if (!text) continue;
        const std::string& word = chapter.targetTerms[i].word;
        const std::string form = firstLetterLike(theGap(*text).text, answer);
        if (isAccepted(form, seen, target)) continue;  // an answer or already taken
        seen.push_back(form);
        int score = 0;
        if (startsWithArticle(word, target) == askedIsNoun) score += 2;
        const bool sameForm = isInflected(theGap(*text).text, word, target) == askedIsInflected;
        if (sameForm) score += 2;
        if (wordCount(form) == wordCount(answer)) score += 1;
        const bool sameGender = !askedArticle.empty() && dictionaryArticle(word, target) == askedArticle;
        if (articleShown && sameGender && sameForm) score += 4;  // fits the article before the gap
        candidates.push_back({form, score});
    }
    std::shuffle(candidates.begin(), candidates.end(), random);
    std::stable_sort(candidates.begin(), candidates.end(),
                     [](const Candidate& a, const Candidate& b) { return a.score > b.score; });

    std::vector<std::string> result;
    for (std::size_t i = 0; i < candidates.size() && result.size() + 1 < kChoiceCount; ++i) {
        result.push_back(candidates[i].text);
    }
    return result;
}

std::optional<GapItem> makeGapItem(const LevelChapter& chapter, std::size_t position, const ProgressMap& gapProgress,
                                   const LanguageProfile& target, std::mt19937& random) {
    const Term& targetTerm = chapter.targetTerms.at(position);
    const Term& nativeTerm = chapter.nativeTerms.at(position);

    std::vector<GapText> usable;
    for (const std::string& sentence : gapSentencePool(targetTerm)) {
        if (std::optional<GapText> text = oneGapText(sentence)) usable.push_back(std::move(*text));
    }
    if (usable.empty()) return std::nullopt;

    GapItem item;
    item.id = targetTerm.id;
    item.sentence = usable[std::uniform_int_distribution<std::size_t>(0, usable.size() - 1)(random)];
    item.answers = theGap(item.sentence).answers;
    const std::vector<std::string> nativeWords = splitAlternatives(nativeTerm.word);
    item.cue = nativeWords.empty() ? nativeTerm.word : nativeWords.front();
    item.cueContext = nativeTerm.context;
    item.hint = targetTerm.hint;
    item.mode = gapModeForBox(boxOf(gapProgress, item.id));

    if (item.mode == GapMode::Choice) {
        item.choices = gapDistractors(chapter, position, item.sentence, item.answers, target, random);
        item.choices.push_back(item.answers.front());
        std::shuffle(item.choices.begin(), item.choices.end(), random);
        if (item.choices.size() < 2) {
            item.mode = GapMode::Typing;
            item.choices.clear();
        }
    }
    return item;
}

std::vector<GapItem> gapRoundItems(const LevelChapter& chapter, const ProgressMap& gapProgress, std::size_t size,
                                   const LanguageProfile& target, std::mt19937& random) {
    std::vector<GapItem> items;
    for (std::size_t position : roundPositions(chapter, gapProgress, chapter.targetTerms.size(), random)) {
        if (items.size() == size) break;
        if (std::optional<GapItem> item = makeGapItem(chapter, position, gapProgress, target, random)) {
            items.push_back(std::move(*item));
        }
    }
    return items;
}

AnswerResult checkGapAnswer(const GapItem& item, const std::string& input, const LanguageProfile& target) {
    return checkAnswer(input, joined(item.answers), target);
}

bool isCorrectGapChoice(const GapItem& item, std::size_t choice) {
    if (choice >= item.choices.size()) return false;
    return std::find(item.answers.begin(), item.answers.end(), item.choices[choice]) != item.answers.end();
}
