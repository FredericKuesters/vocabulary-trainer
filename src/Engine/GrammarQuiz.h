#ifndef VOCABULARY_TRAINER_ENGINE_GRAMMARQUIZ_H
#define VOCABULARY_TRAINER_ENGINE_GRAMMARQUIZ_H

#include "Engine/AnswerCheck.h"
#include "Engine/GapText.h"
#include "Engine/Grammar.h"
#include "Engine/LanguageProfile.h"
#include "Engine/LevelChain.h"
#include "Engine/Progress.h"

#include <cstddef>
#include <map>
#include <optional>
#include <random>
#include <string>
#include <vector>

// Grammar packs: where they appear, when they unlock, rounds and answer checks. Pure logic, no I/O.
//
// A pack appears in the first chapter of the chain from which 80 % of its words and all its key
// words are introduced, and unlocks when 80 % of its words and all its key words are in box 1 or
// higher (the better direction per word) and that chapter is unlocked. A practised pack stays unlocked. Every practice task (forms from the
// table, recognize, complete, apply) has its own Leitner box (progress key "<target>_grammar");
// grammar never changes word percentages or the unlocking of chapters.

inline constexpr std::size_t kGrammarRoundSize = 10;
inline constexpr std::size_t kMaxFormsPerRound = 4;
inline constexpr std::size_t kFormChoiceCount = 4;
inline constexpr double kGrammarWordShare = 0.8;  // share of words that must be introduced / learned
inline constexpr int kGrammarLearnedBox = 1;     // a word counts as learned from this box on

// Progress file key of the grammar exercises of a target language: "es" -> "es_grammar".
std::string grammarProgressKey(const std::string& target);

// ---------- where and when ----------

// Word list ID -> chain position (1-based) of the chapter that introduces it.
using WordPositions = std::map<std::string, std::size_t>;
WordPositions wordPositions(const LevelChain& chain);

// The words of the pack (examples and exercises), each once, in file order.
std::vector<std::string> packWords(const GrammarPack& pack);

// First chain position from which 80 % of the pack's words and all its key words are introduced;
// nothing if that never happens (too many unknown words or an unknown key word).
std::optional<std::size_t> packHomePosition(const GrammarPack& pack, const WordPositions& positions);

// The packs that appear in the chapter at `position`, in load order (level, then folder).
std::vector<const GrammarPack*> packsAt(const std::vector<GrammarPack>& packs, std::size_t position,
                                        const WordPositions& positions);

// Share (0-1) of the pack's words that are in box 1 or higher in at least one direction.
double learnedWordShare(const GrammarPack& pack, const ProgressMap& progress, const ProgressMap& otherDirection);

// True if every key word of the pack is in box 1 or higher in at least one direction (also if it has none).
bool keyWordsLearned(const GrammarPack& pack, const ProgressMap& progress, const ProgressMap& otherDirection);

// True if any practice task of the pack has progress (then it stays unlocked).
bool wasPractised(const GrammarPack& pack, const ProgressMap& grammarProgress);

// Unlocked: the home chapter is unlocked, 80 % of the words and all key words are learned, or it was
// practised.
bool isPackUnlocked(const GrammarPack& pack, bool homeChapterUnlocked, double learnedShare, bool keyWordsAreLearned,
                    const ProgressMap& grammarProgress);

// ---------- forms ----------

// One cell of the table of forms as a question: "ser - tú -> eres".
struct FormItem {
    std::string id;      // "<rule>_form_<row>_<column>" (1-based)
    std::string column;  // "ser"
    std::string label;   // "tú"
    std::string answer;  // "eres"
    std::vector<std::string> choices;  // filled for a round: the answer and other forms of the column
};

// Every cell of the pack's table (without choices), row by row.
std::vector<FormItem> formItems(const GrammarPack& pack);

// The answer and up to kFormChoiceCount - 1 other forms of the same column, shuffled.
std::vector<std::string> formChoices(const GrammarPack& pack, const FormItem& item, std::mt19937& random);

bool isCorrectFormChoice(const FormItem& item, std::size_t choice);

// IDs of everything that has a box: the form cells and the practice exercises (not the examples).
std::vector<std::string> practiceIds(const GrammarPack& pack);

// Progress of the pack in percent (boxes of its practice IDs, as for words).
double packPercent(const GrammarPack& pack, const ProgressMap& grammarProgress);

// ---------- rounds ----------

// One task of a round: either a form or an exercise.
struct GrammarTask {
    std::optional<FormItem> form;
    const GrammarExercise* exercise = nullptr;

    const std::string& id() const { return form ? form->id : exercise->id; }
};

// Up to kMaxFormsPerRound forms and the rest of kGrammarRoundSize from the exercises, each part
// lowest boxes first (random within a box). Order: forms, recognize, complete, apply.
std::vector<GrammarTask> grammarRound(const GrammarPack& pack, const ProgressMap& grammarProgress,
                                      std::mt19937& random);

// ---------- checks ----------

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

// Apply feedback: the answer and the closest solution word by word, with the words that differ.
struct MarkedWord {
    std::string before;   // punctuation before the word, e.g. "¿"
    std::string text;     // the word as typed / as in the solution
    std::string after;    // punctuation after the word, e.g. "?"
    bool marked = false;  // wrong, missing, extra or only the accent differs
};
struct ApplyFeedback {
    AnswerResult result = AnswerResult::Wrong;
    std::vector<MarkedWord> answer;
    std::vector<MarkedWord> solution;
};
ApplyFeedback compareApply(const GrammarExercise& exercise, const std::string& input, const LanguageProfile& target);

#endif // VOCABULARY_TRAINER_ENGINE_GRAMMARQUIZ_H
