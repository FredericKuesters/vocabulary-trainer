#ifndef VOCABULARY_TRAINER_ENGINE_GAPQUIZ_H
#define VOCABULARY_TRAINER_ENGINE_GAPQUIZ_H

#include "Engine/AnswerCheck.h"
#include "Engine/GapText.h"
#include "Engine/LanguageProfile.h"
#include "Engine/LevelChain.h"
#include "Engine/Progress.h"

#include <cstddef>
#include <optional>
#include <random>
#include <string>
#include <vector>

// Gap text exercises of Level Mode. Pure logic, no I/O.
//
// Every word has a sentence pool (its example sentence plus the extra sentences from gaps/), each
// with exactly one gap in the target language. One sentence is picked at random per question.
// Gap texts have their own Leitner boxes per word (progress key "<target>_gap"); they do not change
// the word percentages or the unlocking. Low boxes choose from a few words, higher boxes type.

enum class GapMode {
    Choice,  // pick the missing word from kChoiceCount options
    Typing,  // type the missing word
};

inline constexpr int kLastChoiceBox = 1;         // boxes 0-1: choice, from box 2: typing
inline constexpr std::size_t kChoiceCount = 4;   // the answer and up to 3 other words

// Choice up to kLastChoiceBox, typing above.
GapMode gapModeForBox(int box);

// Progress file key of the gap texts of a target language: "es" -> "es_gap".
std::string gapProgressKey(const std::string& target);

// The example sentence first, then the extra gap sentences.
std::vector<std::string> gapSentencePool(const Term& targetTerm);

struct GapItem {
    std::string id;
    GapText sentence;                  // the chosen sentence; exactly one gap
    std::vector<std::string> answers;  // accepted answers of the gap, main form first
    std::string cue;                   // native word shown with the gap (its first alternative)
    std::string cueContext;            // meaning note of the native word, e.g. "dauerhaft" (may be empty)
    std::string hint;                  // hint of the target entry, shown on request
    GapMode mode = GapMode::Typing;
    std::vector<std::string> choices;  // Choice: the main answer and the other words, shuffled
};

// The gap item of the word at `position` of the chapter. The mode follows the word's gap box; a
// choice with fewer than two options becomes typing. Sentences with broken marks or not exactly
// one gap are skipped; without a usable sentence there is no item.
std::optional<GapItem> makeGapItem(const LevelChapter& chapter, std::size_t position, const ProgressMap& gapProgress,
                                   const LanguageProfile& target, std::mt19937& random);

// Up to kChoiceCount - 1 other words for a choice: the gap forms of the other words of the chapter
// (from their example sentences), never equal to an accepted answer and each only once. Words
// like the answer come first: noun or not (by the article of the word), inflected or not (gap form
// differs from the word list form, e.g. "Soy" for "ser"), same number of words. The first letter is
// written like the answer's. If an article of the profile stands directly before the gap in
// `sentence` ("Una ___"), words with the same word list article (same gender) come first; with the
// form rule above they also have the same number. Random among equally good words.
std::vector<std::string> gapDistractors(const LevelChapter& chapter, std::size_t position, const GapText& sentence,
                                        const std::vector<std::string>& accepted, const LanguageProfile& target,
                                        std::mt19937& random);

// Gap items for a round: up to `size` words, lowest gap boxes first (as in roundPositions).
std::vector<GapItem> gapRoundItems(const LevelChapter& chapter, const ProgressMap& gapProgress, std::size_t size,
                                   const LanguageProfile& target, std::mt19937& random);

// Checks a typed answer against all accepted answers (same rules as the word quiz).
AnswerResult checkGapAnswer(const GapItem& item, const std::string& input, const LanguageProfile& target);

// True if `choice` (0-based index into item.choices) is an accepted answer. Out of range is wrong.
bool isCorrectGapChoice(const GapItem& item, std::size_t choice);

#endif // VOCABULARY_TRAINER_ENGINE_GAPQUIZ_H
