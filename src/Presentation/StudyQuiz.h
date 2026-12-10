#ifndef VOCABULARY_TRAINER_PRESENTATION_STUDYQUIZ_H
#define VOCABULARY_TRAINER_PRESENTATION_STUDYQUIZ_H

#include "Engine/LanguageProfile.h"
#include "Engine/Progress.h"
#include "Engine/StudyItem.h"
#include "Presentation/Navigation.h"

#include <cstddef>
#include <istream>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

// The quiz dialog for study items (My Words now, Level Mode later). Works on any stream.

struct StudySummary {
    std::size_t answered = 0;  // graded answers
    std::size_t correct = 0;
    std::size_t almost = 0;    // accent mistakes (counted as wrong)
    bool cancelled = false;    // input ended; the current item was not graded
    Jump jump = Jump::None;    // the user typed a quiz shortcut (/q ...); the current item was not graded
};

// Asks every item in order, until a quiz shortcut (/q, /m, /l, /c) or the end of input. Before answering only the example in the question language is shown,
// the example in the answer language afterwards. "?" shows the hint. Answers are recorded in
// `progress` with the Leitner rule (AlmostCorrect counts as wrong). Each answer is checked with
// the profile of the item's answer language from `profiles`; the answers of colliding cards
// (`otherAnswers`) count as well, but progress always goes to the asked card.
// Asks which box (0-6) to learn, with the jump bar. Returns the box (in `number`) or a jump;
// returns nothing after printing an error for a number above 6. End of input is Jump::Quit.
std::optional<MenuChoice> askBoxToLearn(std::istream& in, std::ostream& out);

StudySummary runStudyQuiz(const std::vector<StudyItem>& items, ProgressMap& progress,
                          const LanguageProfiles& profiles, std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_STUDYQUIZ_H
