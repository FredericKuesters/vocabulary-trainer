#include "Engine/GrammarQuiz.h"

#include "Engine/Leitner.h"
#include "Engine/Utf8Text.h"

#include <algorithm>
#include <set>

namespace {

const std::u32string kPunctuation = U"¿?¡!.,;:\"'«»()–—-";

bool isPunctuation(char32_t c) {
    return kPunctuation.find(c) != std::u32string::npos;
}

int stageRank(const GrammarTask& task) {
    if (task.form) return 0;
    switch (task.exercise->stage) {
        case GrammarStage::Recognize: return 1;
        case GrammarStage::Complete: return 2;
        case GrammarStage::Apply: return 3;
        default: return 4;
    }
}

std::string joined(const std::vector<std::string>& answers) {
    std::string result;
    for (const std::string& answer : answers) result += (result.empty() ? "" : " | ") + answer;
    return result;
}

// Punctuation becomes a space; checkAnswer then collapses the spaces.
std::string withoutPunctuation(const std::string& text) {
    std::u32string letters = decodeUtf8(text);
    for (char32_t& c : letters) {
        if (isPunctuation(c)) c = U' ';
    }
    return encodeUtf8(letters);
}

std::vector<const GapSegment*> gapsOf(const GapText& text) {
    std::vector<const GapSegment*> gaps;
    for (const GapSegment& segment : text.segments) {
        if (segment.isGap) gaps.push_back(&segment);
    }
    return gaps;
}
std::vector<const GapSegment*> gapsOf(const GapText&& text) = delete;  // would point into a temporary

int rank(AnswerResult result) {
    return result == AnswerResult::Correct ? 2 : result == AnswerResult::AlmostCorrect ? 1 : 0;
}

// Lowest boxes first, random within a box; at most `size`.
template <typename T, typename Id>
std::vector<T> lowestFirst(std::vector<T> items, const ProgressMap& progress, std::size_t size, Id id,
                           std::mt19937& random) {
    std::shuffle(items.begin(), items.end(), random);
    std::stable_sort(items.begin(), items.end(),
                     [&](const T& a, const T& b) { return boxOf(progress, id(a)) < boxOf(progress, id(b)); });
    if (items.size() > size) items.resize(size);
    return items;
}

// ---------- word by word comparison ----------

// A sentence split at spaces; each word without its surrounding punctuation.
std::vector<MarkedWord> splitWords(const std::string& sentence) {
    std::vector<MarkedWord> words;
    std::u32string text = decodeUtf8(sentence);
    std::size_t start = 0;
    while (start < text.size()) {
        while (start < text.size() && text[start] == U' ') ++start;
        std::size_t end = start;
        while (end < text.size() && text[end] != U' ') ++end;
        if (end == start) break;
        const std::u32string token = text.substr(start, end - start);
        std::size_t first = 0;
        while (first < token.size() && isPunctuation(token[first])) ++first;
        std::size_t last = token.size();
        while (last > first && isPunctuation(token[last - 1])) --last;
        if (last > first) {
            words.push_back({encodeUtf8(token.substr(0, first)), encodeUtf8(token.substr(first, last - first)),
                             encodeUtf8(token.substr(last)), false});
        }
        start = end;
    }
    return words;
}

struct Alignment {
    int score = 0;  // 2 per equal word, 1 per accent-only difference, -1 per unmatched word
    std::vector<MarkedWord> answer;
    std::vector<MarkedWord> solution;
};

// Weighted longest common subsequence of the two word lists. O(n * m) word comparisons.
Alignment align(std::vector<MarkedWord> answer, std::vector<MarkedWord> solution, const LanguageProfile& language) {
    const std::size_t n = answer.size();
    const std::size_t m = solution.size();
    std::vector<std::vector<int>> weight(n, std::vector<int>(m, 0));
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < m; ++j) weight[i][j] = rank(checkAnswer(answer[i].text, solution[j].text, language));
    }
    std::vector<std::vector<int>> best(n + 1, std::vector<int>(m + 1, 0));
    for (std::size_t i = n; i-- > 0;) {
        for (std::size_t j = m; j-- > 0;) {
            best[i][j] = std::max(best[i + 1][j], best[i][j + 1]);
            if (weight[i][j] > 0) best[i][j] = std::max(best[i][j], best[i + 1][j + 1] + weight[i][j]);
        }
    }
    for (auto& word : answer) word.marked = true;
    for (auto& word : solution) word.marked = true;
    std::size_t i = 0;
    std::size_t j = 0;
    int matched = 0;
    while (i < n && j < m) {
        if (weight[i][j] > 0 && best[i][j] == best[i + 1][j + 1] + weight[i][j]) {
            const bool accentOnly = weight[i][j] == 1;
            answer[i].marked = accentOnly;
            solution[j].marked = accentOnly;
            matched += 2;
            ++i;
            ++j;
        } else if (best[i][j] == best[i + 1][j]) {
            ++i;
        } else {
            ++j;
        }
    }
    const int unmatched = static_cast<int>(n + m) - matched;
    return {best[0][0] - unmatched, std::move(answer), std::move(solution)};
}

} // namespace

std::string grammarProgressKey(const std::string& target) {
    return target + "_grammar";
}

// ---------- where and when ----------

WordPositions wordPositions(const LevelChain& chain) {
    WordPositions positions;
    for (std::size_t i = 0; i < chain.size(); ++i) {
        for (const std::string& id : chain[i].ids()) positions.emplace(id, i + 1);
    }
    return positions;
}

std::vector<std::string> packWords(const GrammarPack& pack) {
    std::vector<std::string> words;
    for (const GrammarExercise& exercise : pack.exercises) {
        for (const std::string& word : exercise.words) {
            if (std::find(words.begin(), words.end(), word) == words.end()) words.push_back(word);
        }
    }
    return words;
}

std::optional<std::size_t> packHomePosition(const GrammarPack& pack, const WordPositions& positions) {
    const std::vector<std::string> words = packWords(pack);
    std::vector<std::size_t> known;
    for (const std::string& word : words) {
        if (const auto found = positions.find(word); found != positions.end()) known.push_back(found->second);
    }
    const std::size_t needed = std::max<std::size_t>(1, (words.size() * 4 + 4) / 5);  // ceil(0.8 * n)
    if (words.empty() || known.size() < needed) return std::nullopt;
    std::sort(known.begin(), known.end());
    std::size_t home = known[needed - 1];
    for (const std::string& key : pack.keyWords) {
        const auto found = positions.find(key);
        if (found == positions.end()) return std::nullopt;
        home = std::max(home, found->second);
    }
    return home;
}

std::vector<const GrammarPack*> packsAt(const std::vector<GrammarPack>& packs, std::size_t position,
                                        const WordPositions& positions) {
    std::vector<const GrammarPack*> result;
    for (const GrammarPack& pack : packs) {
        if (packHomePosition(pack, positions) == position) result.push_back(&pack);
    }
    return result;
}

double learnedWordShare(const GrammarPack& pack, const ProgressMap& progress, const ProgressMap& otherDirection) {
    const std::vector<std::string> words = packWords(pack);
    if (words.empty()) return 0.0;
    const auto learned = std::count_if(words.begin(), words.end(), [&](const std::string& id) {
        return std::max(boxOf(progress, id), boxOf(otherDirection, id)) >= kGrammarLearnedBox;
    });
    return static_cast<double>(learned) / static_cast<double>(words.size());
}

bool keyWordsLearned(const GrammarPack& pack, const ProgressMap& progress, const ProgressMap& otherDirection) {
    return std::all_of(pack.keyWords.begin(), pack.keyWords.end(), [&](const std::string& id) {
        return std::max(boxOf(progress, id), boxOf(otherDirection, id)) >= kGrammarLearnedBox;
    });
}

bool wasPractised(const GrammarPack& pack, const ProgressMap& grammarProgress) {
    const std::vector<std::string> ids = practiceIds(pack);
    return std::any_of(ids.begin(), ids.end(), [&](const std::string& id) { return grammarProgress.count(id) > 0; });
}

bool isPackUnlocked(const GrammarPack& pack, bool homeChapterUnlocked, double learnedShare, bool keyWordsAreLearned,
                    const ProgressMap& grammarProgress) {
    const bool enoughWords = learnedShare + 1e-9 >= kGrammarWordShare;
    return (homeChapterUnlocked && enoughWords && keyWordsAreLearned) || wasPractised(pack, grammarProgress);
}

// ---------- forms ----------

std::vector<FormItem> formItems(const GrammarPack& pack) {
    std::vector<FormItem> items;
    const std::string rule = packRuleName(pack.folder);
    for (std::size_t row = 0; row < pack.forms.size(); ++row) {
        for (std::size_t column = 0; column < pack.formsHeader.size() && column < pack.forms[row].forms.size(); ++column) {
            items.push_back({rule + "_form_" + std::to_string(row + 1) + "_" + std::to_string(column + 1),
                             pack.formsHeader[column], pack.forms[row].label, pack.forms[row].forms[column], {}});
        }
    }
    return items;
}

std::vector<std::string> formChoices(const GrammarPack& pack, const FormItem& item, std::mt19937& random) {
    const auto column = std::find(pack.formsHeader.begin(), pack.formsHeader.end(), item.column) - pack.formsHeader.begin();
    std::vector<std::string> others;
    for (const GrammarFormRow& row : pack.forms) {
        const std::string& form = row.forms.at(static_cast<std::size_t>(column));
        if (form != item.answer && std::find(others.begin(), others.end(), form) == others.end()) others.push_back(form);
    }
    std::shuffle(others.begin(), others.end(), random);
    if (others.size() > kFormChoiceCount - 1) others.resize(kFormChoiceCount - 1);
    others.push_back(item.answer);
    std::shuffle(others.begin(), others.end(), random);
    return others;
}

bool isCorrectFormChoice(const FormItem& item, std::size_t choice) {
    return choice < item.choices.size() && item.choices[choice] == item.answer;
}

std::vector<std::string> practiceIds(const GrammarPack& pack) {
    std::vector<std::string> ids;
    for (const FormItem& item : formItems(pack)) ids.push_back(item.id);
    for (const GrammarExercise& exercise : pack.exercises) {
        if (exercise.stage != GrammarStage::Example) ids.push_back(exercise.id);
    }
    return ids;
}

double packPercent(const GrammarPack& pack, const ProgressMap& grammarProgress) {
    return progressPercent(practiceIds(pack), grammarProgress);
}

// ---------- rounds ----------

std::vector<GrammarTask> grammarRound(const GrammarPack& pack, const ProgressMap& grammarProgress,
                                      std::mt19937& random) {
    std::vector<GrammarTask> round;
    const auto formId = [](const FormItem& item) { return item.id; };
    for (FormItem& item : lowestFirst(formItems(pack), grammarProgress, kMaxFormsPerRound, formId, random)) {
        item.choices = formChoices(pack, item, random);
        round.push_back({std::move(item), nullptr});
    }
    std::vector<const GrammarExercise*> practice;
    for (const GrammarExercise& exercise : pack.exercises) {
        if (exercise.stage != GrammarStage::Example) practice.push_back(&exercise);
    }
    const auto exerciseId = [](const GrammarExercise* exercise) { return exercise->id; };
    for (const GrammarExercise* exercise :
         lowestFirst(practice, grammarProgress, kGrammarRoundSize - round.size(), exerciseId, random)) {
        round.push_back({std::nullopt, exercise});
    }
    std::stable_sort(round.begin(), round.end(),
                     [](const GrammarTask& a, const GrammarTask& b) { return stageRank(a) < stageRank(b); });
    return round;
}

// ---------- checks ----------

GapText exerciseGaps(const GrammarExercise& exercise) {
    GapParseResult parsed = parseGapText(exercise.prompt);
    return parsed.ok ? std::move(parsed.text) : GapText{};
}

bool isCorrectRecognizeChoice(const GrammarExercise& exercise, std::size_t choice) {
    if (choice >= exercise.choices.size()) return false;
    const GapText text = exerciseGaps(exercise);
    const std::vector<const GapSegment*> gaps = gapsOf(text);
    if (gaps.size() != 1) return false;
    const std::vector<std::string>& answers = gaps.front()->answers;
    return std::find(answers.begin(), answers.end(), exercise.choices[choice]) != answers.end();
}

CompleteResult checkComplete(const GrammarExercise& exercise, const std::vector<std::string>& inputs,
                             const LanguageProfile& target) {
    CompleteResult result;
    const GapText text = exerciseGaps(exercise);
    const std::vector<const GapSegment*> gaps = gapsOf(text);
    if (gaps.empty()) return result;
    int worst = 2;
    for (std::size_t i = 0; i < gaps.size(); ++i) {
        const AnswerResult gap = i < inputs.size() ? checkAnswer(inputs[i], joined(gaps[i]->answers), target)
                                                   : AnswerResult::Wrong;
        result.gaps.push_back(gap);
        worst = std::min(worst, rank(gap));
    }
    result.overall = worst == 2 ? AnswerResult::Correct : worst == 1 ? AnswerResult::AlmostCorrect : AnswerResult::Wrong;
    return result;
}

AnswerResult checkApply(const GrammarExercise& exercise, const std::string& input, const LanguageProfile& target) {
    std::vector<std::string> solutions;
    for (const std::string& solution : splitAlternatives(exercise.answer)) {
        solutions.push_back(withoutPunctuation(solution));
    }
    return checkAnswer(withoutPunctuation(input), joined(solutions), target);
}

ApplyFeedback compareApply(const GrammarExercise& exercise, const std::string& input, const LanguageProfile& target) {
    ApplyFeedback feedback;
    feedback.result = checkApply(exercise, input, target);
    std::optional<Alignment> best;
    for (const std::string& solution : splitAlternatives(exercise.answer)) {
        Alignment alignment = align(splitWords(input), splitWords(solution), target);
        if (!best || alignment.score > best->score) best = std::move(alignment);
    }
    if (best) {
        for (MarkedWord& word : best->answer) word.before = word.after = "";  // the answer is shown without punctuation
        feedback.answer = std::move(best->answer);
        feedback.solution = std::move(best->solution);
    }
    return feedback;
}
