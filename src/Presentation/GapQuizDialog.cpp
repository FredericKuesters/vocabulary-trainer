#include "Presentation/GapQuizDialog.h"

#include "Presentation/ConsoleInput.h"
#include "Presentation/Navigation.h"

#include <optional>
#include <string>

namespace {

// What the learner typed: a shortcut, an answer (typed word or choice number), or the input ended.
struct GapInput {
    bool ended = false;
    std::optional<Jump> jump;
    std::string text;
};

void showQuestion(const GapItem& item, std::ostream& out) {
    out << "\nSentence: " << blankedText(item.sentence) << "\n";
    out << "Word: " << item.cue;
    if (!item.cueContext.empty()) out << " (" << item.cueContext << ")";
    out << "\n";
    for (std::size_t i = 0; i < item.choices.size(); ++i) {
        out << (i == 0 ? "" : "   ") << i + 1 << ". " << item.choices[i];
    }
    if (!item.choices.empty()) out << "\n";
}

void showHint(const GapItem& item, std::ostream& out) {
    out << (item.hint.empty() ? "[Hint] No hint available.\n" : "[Hint] " + item.hint + "\n");
}

// The choice number 1..n (surrounding spaces ignored), or nothing for any other text.
std::optional<std::size_t> choiceNumber(const std::string& text, std::size_t count) {
    const auto first = text.find_first_not_of(' ');
    if (first == std::string::npos) return std::nullopt;
    const std::string digits = text.substr(first, text.find_last_not_of(' ') - first + 1);
    if (digits.size() > 2 || digits.find_first_not_of("0123456789") != std::string::npos) return std::nullopt;
    const std::size_t number = std::stoul(digits);
    if (number < 1 || number > count) return std::nullopt;
    return number;
}

// Asks until the input is an answer, a shortcut or the end of input. "?" shows the hint; in a
// choice, anything but a valid number asks again.
GapInput askGapAnswer(const GapItem& item, const LanguageProfile& target, std::istream& in, std::ostream& out) {
    while (true) {
        if (item.mode == GapMode::Choice) {
            out << "Your choice (1-" << item.choices.size() << ") [? for a hint]: ";
        } else {
            out << "Your answer (" << target.name << ") [? for a hint]: ";
        }
        const std::optional<std::string> input = readInputLine(in);
        if (!input) return {true, std::nullopt, ""};
        if (const std::optional<Jump> jump = parseQuizJump(*input)) return {false, jump, ""};
        if (*input == "?") {
            showHint(item, out);
            continue;
        }
        if (item.mode == GapMode::Choice && !choiceNumber(*input, item.choices.size())) {
            out << "[Error] Please type a number from 1 to " << item.choices.size() << ".\n";
            continue;
        }
        return {false, std::nullopt, *input};
    }
}

AnswerResult grade(const GapItem& item, const std::string& text, const LanguageProfile& target) {
    if (item.mode == GapMode::Typing) return checkGapAnswer(item, text, target);
    const std::size_t number = *choiceNumber(text, item.choices.size());
    return isCorrectGapChoice(item, number - 1) ? AnswerResult::Correct : AnswerResult::Wrong;
}

std::string answerText(const GapItem& item) {
    std::string text = item.answers.front();
    for (std::size_t i = 1; i < item.answers.size(); ++i) {
        text += (i == 1 ? " (also accepted: " : ", ") + item.answers[i];
    }
    return item.answers.size() > 1 ? text + ")" : text;
}

void showResult(const GapItem& item, AnswerResult result, std::ostream& out) {
    switch (result) {
        case AnswerResult::Correct: out << "Correct!\n"; break;
        case AnswerResult::AlmostCorrect:
            out << "Almost - check the accents. Correct answer: " << answerText(item) << "\n";
            break;
        case AnswerResult::Wrong: out << "Wrong. Correct answer: " << answerText(item) << "\n"; break;
    }
    out << "Sentence: " << filledText(item.sentence) << "\n";
}

void count(StudySummary& summary, AnswerResult result) {
    ++summary.answered;
    if (result == AnswerResult::Correct) ++summary.correct;
    if (result == AnswerResult::AlmostCorrect) ++summary.almost;
}

} // namespace

StudySummary runGapQuiz(const std::vector<GapItem>& items, ProgressMap& gapProgress, const LanguageProfile& target,
                        std::istream& in, std::ostream& out) {
    StudySummary summary;
    if (!items.empty()) out << "\n" << jumpBar(std::string(1, kQuizPrefix)) << "\n";
    for (const GapItem& item : items) {
        showQuestion(item, out);
        const GapInput input = askGapAnswer(item, target, in, out);
        if (input.ended) {
            summary.cancelled = true;
            break;
        }
        if (input.jump) {
            summary.jump = *input.jump;
            break;
        }
        const AnswerResult result = grade(item, input.text, target);
        showResult(item, result, out);
        recordAnswer(gapProgress, item.id, countsAsCorrect(result));
        count(summary, result);
    }
    return summary;
}
