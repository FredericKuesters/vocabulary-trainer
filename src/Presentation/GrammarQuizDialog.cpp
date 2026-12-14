#include "Presentation/GrammarQuizDialog.h"

#include "Engine/GapText.h"
#include "Engine/Utf8Text.h"
#include "Presentation/ConsoleInput.h"
#include "Presentation/Navigation.h"

#include <algorithm>
#include <optional>
#include <string>

namespace {

// One line of input: text, a quiz shortcut, or the end of input.
struct Line {
    bool ended = false;
    std::optional<Jump> jump;
    std::string text;
};

std::size_t width(const std::string& text) {
    return decodeUtf8(text).size();
}

std::string padded(const std::string& text, std::size_t size) {
    return text + std::string(size > width(text) ? size - width(text) : 0, ' ');
}

void showRule(const GrammarPack& pack, std::ostream& out) {
    out << "[Rule] " << pack.rule << "\n";
    showFormsTable(pack, out);
}

// Asks with `prompt` until the input is not "?" ("?" shows the rule and the table).
Line ask(const std::string& prompt, const GrammarPack& pack, std::istream& in, std::ostream& out) {
    while (true) {
        out << prompt;
        const std::optional<std::string> input = readInputLine(in);
        if (!input) return {true, std::nullopt, ""};
        if (const std::optional<Jump> jump = parseQuizJump(*input)) return {false, jump, ""};
        if (*input != "?") return {false, std::nullopt, *input};
        showRule(pack, out);
    }
}

void showChoices(const std::vector<std::string>& choices, std::ostream& out) {
    for (std::size_t i = 0; i < choices.size(); ++i) out << (i == 0 ? "" : "   ") << i + 1 << ". " << choices[i];
    out << "\n";
}

void showTask(const GrammarTask& task, std::ostream& out) {
    if (task.form) {
        out << "\nForm: " << task.form->column << " - " << task.form->label << " -> ?\n";
        showChoices(task.form->choices, out);
        return;
    }
    const GrammarExercise& exercise = *task.exercise;
    const GapText gaps = exerciseGaps(exercise);
    switch (exercise.stage) {
        case GrammarStage::Recognize:
            out << "\nChoose: " << blankedText(gaps) << "\n        (" << exercise.translation << ")\n";
            showChoices(exercise.choices, out);
            break;
        case GrammarStage::Complete:
            out << "\nComplete: " << blankedText(gaps);
            if (!exercise.cue.empty()) out << "  [" << exercise.cue << "]";
            out << "\n          (" << exercise.translation << ")\n";
            break;
        case GrammarStage::Apply: out << "\nTranslate: " << exercise.prompt << "\n"; break;
        case GrammarStage::Example: break;
    }
}

// The answer of one task: a result plus what the dialog needs for the feedback.
struct Answer {
    AnswerResult result = AnswerResult::Wrong;
    std::vector<std::string> gapInputs;  // complete
    std::string text;                    // apply
};

std::optional<Answer> askChoice(std::size_t count, const GrammarPack& pack, StudySummary& summary,
                                std::istream& in, std::ostream& out, std::size_t& chosen) {
    const std::string prompt = "Your choice (1-" + std::to_string(count) + ") [? for the rule]: ";
    while (true) {
        const Line line = ask(prompt, pack, in, out);
        if (line.ended) summary.cancelled = true;
        if (line.jump) summary.jump = *line.jump;
        if (line.ended || line.jump) return std::nullopt;
        if (const auto number = parseChoice(line.text, count)) {
            chosen = *number - 1;
            return Answer{};
        }
        out << "[Error] Please type a number from 1 to " << count << ".\n";
    }
}

// Reads and grades the answer of one task. Nothing for a jump or the end of input (in `summary`).
std::optional<Answer> answerTask(const GrammarTask& task, const GrammarPack& pack, const LanguageProfile& target,
                                 StudySummary& summary, std::istream& in, std::ostream& out) {
    std::size_t chosen = 0;
    if (task.form) {
        std::optional<Answer> answer = askChoice(task.form->choices.size(), pack, summary, in, out, chosen);
        if (answer) answer->result = isCorrectFormChoice(*task.form, chosen) ? AnswerResult::Correct : AnswerResult::Wrong;
        return answer;
    }
    const GrammarExercise& exercise = *task.exercise;
    if (exercise.stage == GrammarStage::Recognize) {
        std::optional<Answer> answer = askChoice(exercise.choices.size(), pack, summary, in, out, chosen);
        if (answer) {
            answer->result = isCorrectRecognizeChoice(exercise, chosen) ? AnswerResult::Correct : AnswerResult::Wrong;
        }
        return answer;
    }
    const std::string language = "(" + target.name + ") [? for the rule]: ";
    Answer answer;
    if (exercise.stage == GrammarStage::Complete) {
        const std::size_t gaps = gapCount(exerciseGaps(exercise));
        for (std::size_t i = 0; i < gaps; ++i) {
            const std::string label =
                gaps == 1 ? "Your answer " : "Gap " + std::to_string(i + 1) + " of " + std::to_string(gaps) + " ";
            const Line line = ask(label + language, pack, in, out);
            if (line.ended) summary.cancelled = true;
            if (line.jump) summary.jump = *line.jump;
            if (line.ended || line.jump) return std::nullopt;
            answer.gapInputs.push_back(line.text);
        }
        answer.result = checkComplete(exercise, answer.gapInputs, target).overall;
        return answer;
    }
    const Line line = ask("Your answer " + language, pack, in, out);
    if (line.ended) summary.cancelled = true;
    if (line.jump) summary.jump = *line.jump;
    if (line.ended || line.jump) return std::nullopt;
    answer.text = line.text;
    answer.result = checkApply(exercise, line.text, target);
    return answer;
}

std::string resultWord(AnswerResult result) {
    switch (result) {
        case AnswerResult::Correct: return "Correct!";
        case AnswerResult::AlmostCorrect: return "Almost - check the accents.";
        default: return "Wrong.";
    }
}

std::string markedLine(const std::vector<MarkedWord>& words) {
    std::string line;
    for (const MarkedWord& word : words) {
        if (!line.empty()) line += " ";
        line += word.before + (word.marked ? "»" + word.text + "«" : word.text) + word.after;
    }
    return line;
}

// Wrong gaps of a complete exercise: "Gap 2: son -> somos".
void showWrongGaps(const GrammarExercise& exercise, const std::vector<std::string>& inputs,
                   const LanguageProfile& target, std::ostream& out) {
    const GapText text = exerciseGaps(exercise);
    const CompleteResult result = checkComplete(exercise, inputs, target);
    std::size_t gap = 0;
    for (const GapSegment& segment : text.segments) {
        if (!segment.isGap) continue;
        if (result.gaps.at(gap) != AnswerResult::Correct) {
            out << "Gap " << gap + 1 << ": »" << (gap < inputs.size() ? inputs[gap] : "") << "« -> "
                << segment.answers.front() << "\n";
        }
        ++gap;
    }
}

// The result step: result, solved sentence, marked mistakes and the explanation. The solved
// sentence is the one place where a later speech output reads the sentence aloud.
void showFeedback(const GrammarTask& task, const Answer& answer, const LanguageProfile& target, std::ostream& out) {
    if (task.form) {
        out << resultWord(answer.result) << " " << task.form->label << " " << task.form->answer << "\n";
        out << "-> " << task.form->column << ": " << task.form->label << " -> " << task.form->answer << "\n";
        return;
    }
    const GrammarExercise& exercise = *task.exercise;
    if (exercise.stage == GrammarStage::Apply) {
        const ApplyFeedback feedback = compareApply(exercise, answer.text, target);
        if (answer.result == AnswerResult::Correct) {
            out << "Correct! " << markedLine(feedback.solution) << "\n";
        } else {
            out << resultWord(answer.result) << "\n";
            out << "Your answer: " << markedLine(feedback.answer) << "\n";
            out << "Correct:     " << markedLine(feedback.solution) << "\n";
        }
    } else {
        out << resultWord(answer.result) << " " << filledText(exerciseGaps(exercise)) << "\n";
        if (exercise.stage == GrammarStage::Complete && answer.result != AnswerResult::Correct) {
            showWrongGaps(exercise, answer.gapInputs, target, out);
        }
    }
    if (!exercise.explanation.empty()) out << "-> " << exercise.explanation << "\n";
}

} // namespace

void showFormsTable(const GrammarPack& pack, std::ostream& out) {
    if (pack.forms.empty()) return;
    std::size_t labelWidth = 0;
    for (const GrammarFormRow& row : pack.forms) labelWidth = std::max(labelWidth, width(row.label));
    std::vector<std::size_t> columnWidth;
    for (std::size_t c = 0; c < pack.formsHeader.size(); ++c) {
        std::size_t size = width(pack.formsHeader[c]);
        for (const GrammarFormRow& row : pack.forms) size = std::max(size, width(row.forms.at(c)));
        columnWidth.push_back(size);
    }
    const auto line = [&](const std::string& label, const std::vector<std::string>& cells) {
        std::string text = "  " + padded(label, labelWidth);
        for (std::size_t c = 0; c < cells.size(); ++c) text += "   " + padded(cells[c], columnWidth[c]);
        out << text.substr(0, text.find_last_not_of(' ') + 1) << "\n";  // no spaces at the end
    };
    line("", pack.formsHeader);
    for (const GrammarFormRow& row : pack.forms) line(row.label, row.forms);
}

StudySummary runGrammarQuiz(const std::vector<GrammarTask>& tasks, const GrammarPack& pack,
                            ProgressMap& grammarProgress, const LanguageProfile& target, std::istream& in,
                            std::ostream& out) {
    StudySummary summary;
    if (!tasks.empty()) out << "\n" << jumpBar(std::string(1, kQuizPrefix)) << "\n";
    for (const GrammarTask& task : tasks) {
        showTask(task, out);
        const std::optional<Answer> answer = answerTask(task, pack, target, summary, in, out);
        if (!answer) break;
        showFeedback(task, *answer, target, out);
        recordAnswer(grammarProgress, task.id(), countsAsCorrect(answer->result));
        ++summary.answered;
        if (answer->result == AnswerResult::Correct) ++summary.correct;
        if (answer->result == AnswerResult::AlmostCorrect) ++summary.almost;
    }
    return summary;
}
