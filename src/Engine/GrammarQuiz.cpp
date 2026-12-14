#include "Engine/GrammarQuiz.h"

#include "Engine/GapText.h"
#include "Engine/Leitner.h"
#include "Engine/LevelProgress.h"
#include "Engine/Utf8Text.h"

#include <algorithm>

namespace {

int stageRank(GrammarStage stage) {
    switch (stage) {
        case GrammarStage::Recognize: return 0;
        case GrammarStage::Complete: return 1;
        case GrammarStage::Apply: return 2;
        default: return 3;
    }
}

std::string joined(const std::vector<std::string>& answers) {
    std::string result;
    for (const std::string& answer : answers) result += (result.empty() ? "" : " | ") + answer;
    return result;
}

// Punctuation becomes a space; checkAnswer then collapses the spaces.
std::string withoutPunctuation(const std::string& text) {
    static const std::u32string kPunctuation = U"¿?¡!.,;:\"'«»()–—-";
    std::u32string letters = decodeUtf8(text);
    for (char32_t& c : letters) {
        if (kPunctuation.find(c) != std::u32string::npos) c = U' ';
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

} // namespace

std::string grammarProgressKey(const std::string& target) {
    return target + "_grammar";
}

const LevelChapter* chapterOfPack(const LevelChain& chain, const GrammarPack& pack) {
    for (const LevelChapter& chapter : chain) {
        if (chapter.level == pack.level && chapter.topic == pack.chapter) return &chapter;
    }
    return nullptr;
}

std::vector<const GrammarPack*> chapterPacks(const std::vector<GrammarPack>& packs, const LevelChapter& chapter) {
    std::vector<const GrammarPack*> result;
    for (const GrammarPack& pack : packs) {
        if (pack.level == chapter.level && pack.chapter == chapter.topic) result.push_back(&pack);
    }
    std::stable_sort(result.begin(), result.end(),
                     [](const GrammarPack* a, const GrammarPack* b) { return a->order < b->order; });
    return result;
}

int bestLowestBox(const LevelChapter& chapter, const ProgressMap& progress, const ProgressMap& otherDirection) {
    return std::max(lowestBox(chapter, progress), lowestBox(chapter, otherDirection));
}

bool isPackUnlocked(const GrammarPack& pack, int bestLowestBox, const ProgressMap& grammarProgress) {
    if (bestLowestBox >= pack.order) return true;
    const std::vector<std::string> ids = practiceIds(pack);
    return std::any_of(ids.begin(), ids.end(), [&](const std::string& id) { return grammarProgress.count(id) > 0; });
}

std::vector<std::string> practiceIds(const GrammarPack& pack) {
    std::vector<std::string> ids;
    for (const GrammarExercise& exercise : pack.exercises) {
        if (exercise.stage != GrammarStage::Example) ids.push_back(exercise.id);
    }
    return ids;
}

double packPercent(const GrammarPack& pack, const ProgressMap& grammarProgress) {
    return progressPercent(practiceIds(pack), grammarProgress);
}

std::vector<const GrammarExercise*> grammarRound(const GrammarPack& pack, const ProgressMap& grammarProgress,
                                                 std::size_t size, std::mt19937& random) {
    std::vector<const GrammarExercise*> practice;
    for (const GrammarExercise& exercise : pack.exercises) {
        if (exercise.stage != GrammarStage::Example) practice.push_back(&exercise);
    }
    std::shuffle(practice.begin(), practice.end(), random);
    std::stable_sort(practice.begin(), practice.end(), [&](const GrammarExercise* a, const GrammarExercise* b) {
        return boxOf(grammarProgress, a->id) < boxOf(grammarProgress, b->id);
    });
    if (practice.size() > size) practice.resize(size);
    std::stable_sort(practice.begin(), practice.end(), [](const GrammarExercise* a, const GrammarExercise* b) {
        return stageRank(a->stage) < stageRank(b->stage);
    });
    return practice;
}

GapText exerciseGaps(const GrammarExercise& exercise) {
    GapParseResult parsed = parseGapText(exercise.prompt);
    return parsed.ok ? std::move(parsed.text) : GapText{};
}

bool isCorrectRecognizeChoice(const GrammarExercise& exercise, std::size_t choice) {
    if (choice >= exercise.choices.size()) return false;
    const GapText text = exerciseGaps(exercise);  // keep it alive: gapsOf points into it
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
