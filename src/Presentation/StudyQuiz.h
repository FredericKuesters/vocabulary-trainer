#ifndef VOCABULARY_TRAINER_PRESENTATION_STUDYQUIZ_H
#define VOCABULARY_TRAINER_PRESENTATION_STUDYQUIZ_H

#include "Engine/Progress.h"
#include "Engine/StudyItem.h"

#include <cstddef>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

// The quiz dialog for study items (My Words now, Level Mode later). Works on any stream.

struct StudySummary {
    std::size_t answered = 0;  // graded answers
    std::size_t correct = 0;
    std::size_t almost = 0;    // accent mistakes (counted as wrong)
    bool cancelled = false;    // input ended; the current item was not graded
};

// "German" / "Spanish"
std::string answerLanguageName(AnswerLanguage language);

// Asks every item in order. Before answering only the example in the question language is shown,
// the example in the answer language afterwards. "?" shows the hint. Answers are recorded in
// `progress` with the Leitner rule (AlmostCorrect counts as wrong).
StudySummary runStudyQuiz(const std::vector<StudyItem>& items, ProgressMap& progress,
                          std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_STUDYQUIZ_H
