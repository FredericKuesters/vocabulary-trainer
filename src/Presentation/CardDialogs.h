#ifndef VOCABULARY_TRAINER_PRESENTATION_CARDDIALOGS_H
#define VOCABULARY_TRAINER_PRESENTATION_CARDDIALOGS_H

#include "Engine/Card.h"

#include <cstddef>
#include <istream>
#include <ostream>
#include <vector>

// Dialogs that change cards. They work on any stream so they can be tested without a console.

struct QuizSummary {
    std::size_t answered = 0;  // words that were graded
    std::size_t correct = 0;
    bool cancelled = false;    // input ended before all words were asked
};

// Asks the cards at `questions` in this order and applies the Leitner rules to each answer.
// If the input ends, the quiz stops: the current word is not graded and keeps its box.
QuizSummary runQuiz(std::vector<Card>& cards, const std::vector<std::size_t>& questions,
                    std::istream& in, std::ostream& out);

enum class EditOutcome {
    Changed,        // the chosen field got a new value
    InvalidChoice,  // choice was not 1-4, nothing changed
    Cancelled,      // input ended, nothing changed
};

// Edits field `choice` (1 foreign word, 2 translation, 3 hint, 4 example sentence).
EditOutcome editCardField(Card& card, int choice, std::istream& in, std::ostream& out);

// Asks for a new card and appends it. Returns true if a card was added.
// If the input ends before all fields are entered, nothing is added.
bool addNewCard(std::vector<Card>& cards, std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_CARDDIALOGS_H
