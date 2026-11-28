#include "Presentation/CardDialogs.h"

#include "Engine/Leitner.h"
#include "Presentation/ConsoleInput.h"

#include <string>

namespace {

// Keeps asking until the input is not a hint request ("?").
std::string askCard(const Card& card, std::istream& in, std::ostream& out) {
    while (true) {
        out << "\nWhat does this word mean: " << card.foreignWord << "?\n";
        out << "Your answer (German) [or type ? for a hint]: ";
        const std::string input = readLine(in);
        if (input != "?") {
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

void editField(std::string& field, const std::string& prompt, const std::string& message,
               std::istream& in, std::ostream& out) {
    out << prompt << " (current: " << field << "):\n";
    field = readLine(in);
    out << "[Info] " << message << "\n";
}

} // namespace

QuizSummary runQuiz(std::vector<Card>& cards, const std::vector<std::size_t>& questions,
                    std::istream& in, std::ostream& out) {
    QuizSummary summary;
    for (std::size_t index : questions) {
        Card& card = cards[index];
        const bool correct = isCorrectAnswer(card, askCard(card, in, out));
        showResult(card, correct, out);
        applyAnswer(card, correct);
        ++summary.answered;
        if (correct) ++summary.correct;
    }
    return summary;
}

EditOutcome editCardField(Card& card, int choice, std::istream& in, std::ostream& out) {
    switch (choice) {
        case 1: editField(card.foreignWord, "New foreign word", "Foreign word updated!", in, out); break;
        case 2: editField(card.translation, "New translation", "Translation updated!", in, out); break;
        case 3: editField(card.hint, "New hint", "Hint updated!", in, out); break;
        case 4: editField(card.exampleSentence, "New example sentence", "Example sentence updated!", in, out); break;
        default: out << "[Error] Invalid choice!\n"; return EditOutcome::InvalidChoice;
    }
    return EditOutcome::Changed;
}

bool addNewCard(std::vector<Card>& cards, std::istream& in, std::ostream& out) {
    cards.push_back(readNewCard(in, out));
    return true;
}
