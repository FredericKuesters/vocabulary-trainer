#ifndef VOCABULARY_TRAINER_PRESENTATION_GRAMMARQUIZDIALOG_H
#define VOCABULARY_TRAINER_PRESENTATION_GRAMMARQUIZDIALOG_H

#include "Engine/GrammarQuiz.h"
#include "Presentation/StudyQuiz.h"

#include <istream>
#include <ostream>
#include <string>
#include <vector>

// The exercise dialog of a grammar pack. Works on any stream.
//
// Recognize: numbered choices, type the number. Complete: type the missing form, one line per gap.
// Apply: translate the native sentence. "?" shows the rule of the pack, a quiz shortcut (/q, /m,
// /l, /c) stops the round without grading the current exercise, the end of input cancels it.
// Every graded answer goes to `grammarProgress` (an accent mistake counts as wrong).
StudySummary runGrammarQuiz(const std::vector<const GrammarExercise*>& exercises, const std::string& rule,
                            ProgressMap& grammarProgress, const LanguageProfile& target, std::istream& in,
                            std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_GRAMMARQUIZDIALOG_H
