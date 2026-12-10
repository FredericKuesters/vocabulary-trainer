#include "Presentation/StudyQuiz.h"

#include "Engine/AnswerCheck.h"
#include "Engine/Leitner.h"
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

// "das Wetter (also accepted: die Zeit)" for collisions, otherwise just the answer.
std::string answerText(const StudyItem& item) {
    std::string text = item.answer;
    for (std::size_t i = 0; i < item.otherAnswers.size(); ++i) {
        text += (i == 0 ? " (also accepted: " : ", ") + item.otherAnswers[i];
    }
    return item.otherAnswers.empty() ? text : text + ")";
}

void showResult(const StudyItem& item, AnswerResult result, std::ostream& out) {
    const bool collision = !item.otherAnswers.empty();
    const std::string label = collision ? "This card: " : "Correct answer: ";
    switch (result) {
        case AnswerResult::Correct:
            out << "Correct!";
            if (collision) out << " " << label << answerText(item);
            out << "\n";
            break;
        case AnswerResult::AlmostCorrect:
            out << "Almost - check the accents. " << label << answerText(item) << "\n";
            break;
        case AnswerResult::Wrong: out << "Wrong. " << label << answerText(item) << "\n"; break;
    }
    if (!item.answerExample.empty()) {
        out << "Example: " << item.answerExample << "\n";
    }
}

int rank(AnswerResult result) {
    return result == AnswerResult::Correct ? 2 : result == AnswerResult::AlmostCorrect ? 1 : 0;
}

// Best result over the card's own answer and the answers of colliding cards.
AnswerResult checkAllAnswers(const std::string& input, const StudyItem& item, const LanguageProfile& language) {
    AnswerResult best = checkAnswer(input, item.answer, language);
    for (const std::string& other : item.otherAnswers) {
        const AnswerResult result = checkAnswer(input, other, language);
        if (rank(result) > rank(best)) best = result;
    }
    return best;
}

void count(StudySummary& summary, AnswerResult result) {
    ++summary.answered;
    if (result == AnswerResult::Correct) ++summary.correct;
    if (result == AnswerResult::AlmostCorrect) ++summary.almost;
}

} // namespace

std::optional<MenuChoice> askBoxToLearn(std::istream& in, std::ostream& out) {
    out << jumpBar() << "\nWhich box do you want to learn? (0-6): ";
    const MenuChoice choice = readMenuChoice(in, out);
    if (choice.jump == Jump::None && choice.number > kMaxBox) {
        out << "[Error] Please choose a box from 0 to 6.\n";
        return std::nullopt;
    }
    return choice;
}

StudySummary runStudyQuiz(const std::vector<StudyItem>& items, ProgressMap& progress,
                          const LanguageProfiles& profiles, std::istream& in, std::ostream& out) {
    StudySummary summary;
    if (!items.empty()) out << "\n" << jumpBar(std::string(1, kQuizPrefix)) << "\n";
    for (const StudyItem& item : items) {
        const LanguageProfile& language = profiles.at(item.answerLanguage);
        showQuestion(item, out);
        const std::optional<std::string> answer = askAnswer(item, language, in, out);
        if (!answer) {
            summary.cancelled = true;
            break;
        }
        if (const std::optional<Jump> jump = parseQuizJump(*answer)) {
            summary.jump = *jump;
            break;
        }
        const AnswerResult result = checkAllAnswers(*answer, item, language);
        showResult(item, result, out);
        recordAnswer(progress, item.id, countsAsCorrect(result));
        count(summary, result);
    }
    return summary;
}
