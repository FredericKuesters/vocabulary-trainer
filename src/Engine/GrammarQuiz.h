#ifndef VOCABULARY_TRAINER_ENGINE_GRAMMARQUIZ_H
#define VOCABULARY_TRAINER_ENGINE_GRAMMARQUIZ_H

#include "Engine/AnswerCheck.h"
#include "Engine/GapText.h"
#include "Engine/Grammar.h"
#include "Engine/LanguageProfile.h"
#include "Engine/LevelChain.h"
#include "Engine/Progress.h"

#include <cstddef>
#include <random>
#include <string>
#include <vector>

// Grammar pack exercises: unlocking, rounds and answer checks. Pure logic, no I/O.
//
// Every practice exercise (recognize, complete, apply) has its own Leitner box (progress key
// "<target>_grammar"); examples are only shown. Grammar does not change word percentages or the
// unlocking of chapters.

inline constexpr std::size_t kGrammarRoundSize = 10;

// Progress file key of the grammar exercises of a target language: "es" -> "es_grammar".
std::string grammarProgressKey(const std::string& target);

// The chapter of the chain a pack belongs to (same level and topic), or nullptr.
const LevelChapter* chapterOfPack(const LevelChain& chain, const GrammarPack& pack);

// The packs of one chapter, ordered by their pack number.
std::vector<const GrammarPack*> chapterPacks(const std::vector<GrammarPack>& packs, const LevelChapter& chapter);

// The better lowest box of the chapter in the two directions (switching the direction never
// locks a pack again).
int bestLowestBox(const LevelChapter& chapter, const ProgressMap& progress, const ProgressMap& otherDirection);

// Pack n is unlocked when every word of its chapter is out of box n - 1 (bestLowestBox >= n). A
// pack with any grammar progress stays unlocked, even if the boxes of the words drop later.
bool isPackUnlocked(const GrammarPack& pack, int bestLowestBox, const ProgressMap& grammarProgress);

// IDs of the practice exercises (everything except examples), in file order.
std::vector<std::string> practiceIds(const GrammarPack& pack);

// Progress of the pack in percent: boxes of its practice exercises (as for words).
double packPercent(const GrammarPack& pack, const ProgressMap& grammarProgress);

// Up to `size` practice exercises: lowest boxes first (random within a box), then ordered by
// stage: recognize, complete, apply.
std::vector<const GrammarExercise*> grammarRound(const GrammarPack& pack, const ProgressMap& grammarProgress,
                                                 std::size_t size, std::mt19937& random);

// Gaps of an exercise prompt (empty if the prompt has broken marks).
GapText exerciseGaps(const GrammarExercise& exercise);

// Recognize: true if `choice` (0-based) is an accepted answer of the gap. Out of range is wrong.
bool isCorrectRecognizeChoice(const GrammarExercise& exercise, std::size_t choice);

// Complete: one input per gap, in order. Correct only if every gap is correct; AlmostCorrect if
// none is wrong but at least one has an accent mistake (counts as wrong).
struct CompleteResult {
    AnswerResult overall = AnswerResult::Wrong;
    std::vector<AnswerResult> gaps;  // one result per gap
};
CompleteResult checkComplete(const GrammarExercise& exercise, const std::vector<std::string>& inputs,
                             const LanguageProfile& target);

// Apply: compares the typed sentence with every solution, ignoring case, extra spaces and
// punctuation (¿ ? ¡ ! . , ; : quotes and brackets); accents as in the word quiz.
AnswerResult checkApply(const GrammarExercise& exercise, const std::string& input, const LanguageProfile& target);

#endif // VOCABULARY_TRAINER_ENGINE_GRAMMARQUIZ_H
