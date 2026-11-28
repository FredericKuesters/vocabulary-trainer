#ifndef VOCABULARY_TRAINER_ENGINE_ANSWERCHECK_H
#define VOCABULARY_TRAINER_ENGINE_ANSWERCHECK_H

#include "Engine/LanguageProfile.h"

#include <string>
#include <vector>

// Answer checking driven by the profile of the answer language. Pure logic, no I/O.
//
// Always: case and surrounding/extra spaces are ignored; the expected field may hold several
// valid answers separated by " | ".
// From the profile: a leading article is ignored if answer_article is "optional"; spellings
// (ä=ae) count as equal; if only accent characters (á=a) differ, the result is AlmostCorrect,
// which counts as wrong.

enum class AnswerResult { Correct, AlmostCorrect, Wrong };

// Splits a word field at " | " into trimmed, non-empty alternatives.
std::vector<std::string> splitAlternatives(const std::string& field);

// Form used to decide whether two texts count as the same answer in `language` (case, spaces,
// article rule and spellings applied), as UTF-8.
std::string comparisonForm(const std::string& text, const LanguageProfile& language);

// Compares the input with every alternative in `expected` and returns the best result.
AnswerResult checkAnswer(const std::string& input, const std::string& expected, const LanguageProfile& language);

// Only Correct counts as a correct answer for the Leitner boxes.
inline bool countsAsCorrect(AnswerResult result) {
    return result == AnswerResult::Correct;
}

#endif // VOCABULARY_TRAINER_ENGINE_ANSWERCHECK_H
