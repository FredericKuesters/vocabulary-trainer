#include "Presentation/StudyQuiz.h"

#include "Engine/AnswerCheck.h"
#include "Presentation/ConsoleInput.h"

#include <optional>

namespace {

void showQuestion(const StudyItem& item, std::ostream& out) {
    out << "\nWord: " << item.question;
    if (!item.questionContext.empty()) {
        out << " (" << item.questionContext << ")";
    }
    out << "\n";
    if (!item.questionExample.empty()) {
        out << "Example: " << item.questionExample << "\n";
    }
}

void showHint(const StudyItem& item, std::ostream& out) {
    out << (item.hint.empty() ? "[Hint] No hint available.\n" : "[Hint] " + item.hint + "\n");
}

// Asks until the input is not "?". Returns nothing if the input ends.
std::optional<std::string> askAnswer(const StudyItem& item, const LanguageProfile& language,
                                     std::istream& in, std::ostream& out) {
    while (true) {
        out << "Your answer (" << language.name << ") [? for a hint]: ";
        const std::optional<std::string> input = readInputLine(in);
        if (!input || *input != "?") {
            return input;
        }
        showHint(item, out);
    }
}

void showResult(const StudyItem& item, AnswerResult result, std::ostream& out) {
    switch (result) {
        case AnswerResult::Correct: out << "Correct!\n"; break;
        case AnswerResult::AlmostCorrect:
            out << "Almost - check the accents. Correct answer: " << item.answer << "\n";
            break;
        case AnswerResult::Wrong: out << "Wrong. Correct answer: " << item.answer << "\n"; break;
    }
    if (!item.answerExample.empty()) {
        out << "Example: " << item.answerExample << "\n";
    }
}

void count(StudySummary& summary, AnswerResult result) {
    ++summary.answered;
    if (result == AnswerResult::Correct) ++summary.correct;
    if (result == AnswerResult::AlmostCorrect) ++summary.almost;
}

} // namespace

StudySummary runStudyQuiz(const std::vector<StudyItem>& items, ProgressMap& progress,
                          const LanguageProfiles& profiles, std::istream& in, std::ostream& out) {
    StudySummary summary;
    for (const StudyItem& item : items) {
        const LanguageProfile& language = profiles.at(item.answerLanguage);
        showQuestion(item, out);
        const std::optional<std::string> answer = askAnswer(item, language, in, out);
        if (!answer) {
            summary.cancelled = true;
            break;
        }
        const AnswerResult result = checkAnswer(*answer, item.answer, language);
        showResult(item, result, out);
        recordAnswer(progress, item.id, countsAsCorrect(result));
        count(summary, result);
    }
    return summary;
}
