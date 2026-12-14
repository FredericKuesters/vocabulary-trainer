#ifndef VOCABULARY_TRAINER_PRESENTATION_GRAMMARQUIZDIALOG_H
#define VOCABULARY_TRAINER_PRESENTATION_GRAMMARQUIZDIALOG_H

#include "Engine/GrammarQuiz.h"
#include "Presentation/StudyQuiz.h"

#include <istream>
#include <ostream>
#include <vector>

// The exercise dialog of a grammar pack. Works on any stream.
//
// Forms and recognize: numbered choices, type the number. Complete: type the missing forms, one
// line per gap. Apply: translate the native sentence. Recognize and complete show the native
// translation. "?" shows the rule and the table of forms. After every answer: the result, the
// solved sentence (the place where it will be read aloud later) and the short explanation; wrong
// gaps and wrong words of a translation are marked with »…«. A quiz shortcut (/q, /m, /l, /c)
// stops the round without grading the current task, the end of input cancels it. Every graded
// answer goes to `grammarProgress` (an accent mistake counts as wrong).
StudySummary runGrammarQuiz(const std::vector<GrammarTask>& tasks, const GrammarPack& pack,
                            ProgressMap& grammarProgress, const LanguageProfile& target, std::istream& in,
                            std::ostream& out);

// The table of forms of a pack in aligned columns (nothing if the pack has none).
void showFormsTable(const GrammarPack& pack, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_GRAMMARQUIZDIALOG_H
