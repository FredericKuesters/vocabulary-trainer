#ifndef VOCABULARY_TRAINER_PRESENTATION_GAPQUIZDIALOG_H
#define VOCABULARY_TRAINER_PRESENTATION_GAPQUIZDIALOG_H

#include "Engine/GapQuiz.h"
#include "Engine/LanguageProfile.h"
#include "Engine/Progress.h"
#include "Presentation/StudyQuiz.h"

#include <istream>
#include <ostream>
#include <vector>

// The gap text dialog of Level Mode. Works on any stream.
//
// Each item shows the sentence with "___" and the native word. Choice items list numbered words
// (type the number), typing items ask for the word. "?" shows the hint, a quiz shortcut (/q, /m,
// /l, /c) stops the round without grading the current item, the end of input cancels it. Every
// graded answer goes to `gapProgress` with the Leitner rule (an accent mistake counts as wrong).
StudySummary runGapQuiz(const std::vector<GapItem>& items, ProgressMap& gapProgress, const LanguageProfile& target,
                        std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_GAPQUIZDIALOG_H
