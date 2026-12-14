#include "Presentation/GrammarQuizDialog.h"

#include "Engine/GapText.h"
#include "Presentation/ConsoleInput.h"
#include "Presentation/Navigation.h"

#include <optional>

namespace {

// One line of input: text, a quiz shortcut, or the end of input.
struct Line {
    bool ended = false;
    std::optional<Jump> jump;
    std::string text;
};

// Asks with `prompt` until the input is not "?" ("?" shows the rule).
Line ask(const std::string& prompt, const std::string& rule, std::istream& in, std::ostream& out) {
    while (true) {
        out << prompt;
        const std::optional<std::string> input = readInputLine(in);
        if (!input) return {true, std::nullopt, ""};
        if (const std::optional<Jump> jump = parseQuizJump(*input)) return {false, jump, ""};
        if (*input != "?") return {false, std::nullopt, *input};
        out << "[Rule] " << rule << "\n";
    }
}

std::size_t gapCountOf(const GrammarExercise& exercise) {
    return gapCount(exerciseGaps(exercise));
}

void showExercise(const GrammarExercise& exercise, std::ostream& out) {
    const GapText gaps = exerciseGaps(exercise);
    switch (exercise.stage) {
        case GrammarStage::Recognize:
            out << "\nChoose: " << blankedText(gaps) << "\n";
            for (std::size_t i = 0; i < exercise.choices.size(); ++i) {
                out << (i == 0 ? "" : "   ") << i + 1 << ". " << exercise.choices[i];
            }
            out << "\n";
            break;
        case GrammarStage::Complete:
            out << "\nComplete: " << blankedText(gaps);
            if (!exercise.cue.empty()) out << "  (" << exercise.cue << ")";
            out << "\n";
            break;
        case GrammarStage::Apply: out << "\nTranslate: " << exercise.prompt << "\n"; break;
        case GrammarStage::Example: break;
    }
}

// Reads the answer(s) of one exercise and grades them. Returns nothing for a jump or the end of
// input (stored in `summary`).
std::optional<AnswerResult> answerExercise(const GrammarExercise& exercise, const std::string& rule,
                                           const LanguageProfile& target, StudySummary& summary, std::istream& in,
                                           std::ostream& out) {
    const auto stop = [&summary](const Line& line) {
        if (line.ended) summary.cancelled = true;
        if (line.jump) summary.jump = *line.jump;
        return line.ended || line.jump.has_value();
    };
    const std::string language = "(" + target.name + ") [? for the rule]: ";
    if (exercise.stage == GrammarStage::Recognize) {
        const std::string prompt = "Your choice (1-" + std::to_string(exercise.choices.size()) + ") [? for the rule]: ";
        while (true) {
            const Line line = ask(prompt, rule, in, out);
            if (stop(line)) return std::nullopt;
            if (const auto number = parseChoice(line.text, exercise.choices.size())) {
                return isCorrectRecognizeChoice(exercise, *number - 1) ? AnswerResult::Correct : AnswerResult::Wrong;
            }
            out << "[Error] Please type a number from 1 to " << exercise.choices.size() << ".\n";
        }
    }
    if (exercise.stage == GrammarStage::Complete) {
        const std::size_t gaps = gapCountOf(exercise);
        std::vector<std::string> inputs;
        for (std::size_t i = 0; i < gaps; ++i) {
            const std::string label = gaps == 1 ? "Your answer " : "Gap " + std::to_string(i + 1) + " of " +
                                                                       std::to_string(gaps) + " ";
            const Line line = ask(label + language, rule, in, out);
            if (stop(line)) return std::nullopt;
            inputs.push_back(line.text);
        }
        return checkComplete(exercise, inputs, target).overall;
    }
    const Line line = ask("Your answer " + language, rule, in, out);
    if (stop(line)) return std::nullopt;
    return checkApply(exercise, line.text, target);
}

std::string solution(const GrammarExercise& exercise) {
    if (exercise.stage != GrammarStage::Apply) return filledText(exerciseGaps(exercise));
    const std::vector<std::string> solutions = splitAlternatives(exercise.answer);
    std::string text = solutions.empty() ? "" : solutions.front();
    for (std::size_t i = 1; i < solutions.size(); ++i) text += (i == 1 ? " (also accepted: " : ", ") + solutions[i];
    return solutions.size() > 1 ? text + ")" : text;
}

void showResult(const GrammarExercise& exercise, AnswerResult result, std::ostream& out) {
    switch (result) {
        case AnswerResult::Correct: out << "Correct! " << solution(exercise) << "\n"; break;
        case AnswerResult::AlmostCorrect:
            out << "Almost - check the accents. Correct: " << solution(exercise) << "\n";
            break;
        case AnswerResult::Wrong: out << "Wrong. Correct: " << solution(exercise) << "\n"; break;
    }
}

} // namespace

StudySummary runGrammarQuiz(const std::vector<const GrammarExercise*>& exercises, const std::string& rule,
                            ProgressMap& grammarProgress, const LanguageProfile& target, std::istream& in,
                            std::ostream& out) {
    StudySummary summary;
    if (!exercises.empty()) out << "\n" << jumpBar(std::string(1, kQuizPrefix)) << "\n";
    for (const GrammarExercise* exercise : exercises) {
        showExercise(*exercise, out);
        const std::optional<AnswerResult> result = answerExercise(*exercise, rule, target, summary, in, out);
        if (!result) break;
        showResult(*exercise, *result, out);
        recordAnswer(grammarProgress, exercise->id, countsAsCorrect(*result));
        ++summary.answered;
        if (*result == AnswerResult::Correct) ++summary.correct;
        if (*result == AnswerResult::AlmostCorrect) ++summary.almost;
    }
    return summary;
}
