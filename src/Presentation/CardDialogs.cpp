#include "Presentation/CardDialogs.h"

#include "Engine/Leitner.h"
#include "Presentation/ConsoleInput.h"

#include <optional>
#include <string>

namespace {

// Keeps asking until the input is not a hint request ("?"). Returns nothing if the input ends.
std::optional<std::string> askCard(const Card& card, std::istream& in, std::ostream& out) {
    while (true) {
        out << "\nWhat does this word mean: " << card.foreignWord << "?\n";
        out << "Your answer (German) [or type ? for a hint]: ";
        const std::optional<std::string> input = readInputLine(in);
        if (!input || *input != "?") {
            return input;
        }
        out << "\n [? Help ?]\n";
        out << "Meaning/definition: " << card.hint << "\n";
    }
}

void showResult(const Card& card, bool correct, std::ostream& out) {
    if (correct) {
        out << "Correct! Well done!\n";
        if (!card.exampleSentence.empty()) {
            out << "Example sentence: " << card.exampleSentence << "\n";
        }
    } else {
        out << "Wrong. The correct answer is: " << card.translation << "\n";
    }
}

// Replaces the field with the next line. Returns false (field unchanged) if the input ends.
bool editField(std::string& field, const std::string& prompt, const std::string& message,
               std::istream& in, std::ostream& out) {
    out << prompt << " (current: " << field << "):\n";
    const std::optional<std::string> line = readInputLine(in);
    if (!line) {
        return false;
    }
    field = *line;
    out << "[Info] " << message << "\n";
    return true;
}

} // namespace

QuizSummary runQuiz(std::vector<Card>& cards, const std::vector<std::size_t>& questions,
                    std::istream& in, std::ostream& out) {
    QuizSummary summary;
    for (std::size_t index : questions) {
        Card& card = cards[index];
        const std::optional<std::string> answer = askCard(card, in, out);
        if (!answer) {
            summary.cancelled = true;
            break;
        }
        const bool correct = isCorrectAnswer(card, *answer);
        showResult(card, correct, out);
        applyAnswer(card, correct);
        ++summary.answered;
        if (correct) ++summary.correct;
    }
    return summary;
}

EditOutcome editCardField(Card& card, int choice, std::istream& in, std::ostream& out) {
    bool edited = false;
    switch (choice) {
        case 1: edited = editField(card.foreignWord, "New foreign word", "Foreign word updated!", in, out); break;
        case 2: edited = editField(card.translation, "New translation", "Translation updated!", in, out); break;
        case 3: edited = editField(card.hint, "New hint", "Hint updated!", in, out); break;
        case 4: edited = editField(card.exampleSentence, "New example sentence", "Example sentence updated!", in, out); break;
        default: out << "[Error] Invalid choice!\n"; return EditOutcome::InvalidChoice;
    }
    return edited ? EditOutcome::Changed : EditOutcome::Cancelled;
}

bool addNewCard(std::vector<Card>& cards, std::istream& in, std::ostream& out) {
    const std::optional<Card> card = readNewCard(in, out);
    if (!card) {
        out << "\n[Info] Input ended, word not added.\n";
        return false;
    }
    cards.push_back(*card);
    return true;
}
