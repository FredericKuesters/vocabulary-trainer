#ifndef VOCABULARY_TRAINER_ENGINE_ANSWERCHECK_H
#define VOCABULARY_TRAINER_ENGINE_ANSWERCHECK_H

#include <string>
#include <vector>

// Answer checking for both learning directions. Pure logic, no I/O.
//
// Both languages: case and surrounding/extra spaces are ignored; the expected field may hold
// several valid answers separated by " | ".
// German answers (ES -> DE): a leading German article is ignored and ae/oe/ue/ss count as ä/ö/ü/ß.
// Spanish answers (DE -> ES): articles and accents count. If only accents (incl. ñ and ü) are
// missing or wrong, the result is AlmostCorrect, which counts as wrong.

enum class AnswerLanguage { German, Spanish };

enum class AnswerResult { Correct, AlmostCorrect, Wrong };

// Splits a word field at " | " into trimmed, non-empty alternatives.
std::vector<std::string> splitAlternatives(const std::string& field);

// Compares the input with every alternative in `expected` and returns the best result.
AnswerResult checkAnswer(const std::string& input, const std::string& expected, AnswerLanguage language);

// Only Correct counts as a correct answer for the Leitner boxes.
inline bool countsAsCorrect(AnswerResult result) {
    return result == AnswerResult::Correct;
}

#endif // VOCABULARY_TRAINER_ENGINE_ANSWERCHECK_H
