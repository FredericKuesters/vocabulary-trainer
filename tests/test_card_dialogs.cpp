// Tests for the stream based dialogs in src/Presentation/CardDialogs.*
#include "Presentation/CardDialogs.h"
#include "test_support.h"

#include <sstream>

namespace {

Card card(const std::string& word, const std::string& translation, int box) {
    Card c;
    c.foreignWord = word;
    c.translation = translation;
    c.hint = "hint";
    c.box = box;
    c.exampleSentence = "sentence";
    return c;
}

void testQuizGradesEveryAnswer() {
    std::vector<Card> cards = {card("casa", "Haus", 2), card("perro", "Hund", 2)};
    std::istringstream in("Haus\nfalsch\n");
    std::ostringstream out;
    const QuizSummary summary = runQuiz(cards, {0, 1}, in, out);
    CHECK_EQ(summary.answered, 2u);
    CHECK_EQ(summary.correct, 1u);
    CHECK_EQ(cards[0].box, 3);
    CHECK_EQ(cards[1].box, 1);
}

void testQuizHintDoesNotCountAsAnswer() {
    std::vector<Card> cards = {card("casa", "Haus", 1)};
    std::istringstream in("?\nHaus\n");
    std::ostringstream out;
    const QuizSummary summary = runQuiz(cards, {0}, in, out);
    CHECK_EQ(summary.correct, 1u);
    CHECK(out.str().find("Meaning/definition: hint") != std::string::npos);
}

void testQuizWithoutQuestionsReadsNothing() {
    std::vector<Card> cards = {card("casa", "Haus", 1)};
    std::istringstream in("Haus\n");
    std::ostringstream out;
    const QuizSummary summary = runQuiz(cards, {}, in, out);
    CHECK_EQ(summary.answered, 0u);
    CHECK_EQ(cards[0].box, 1);
}

void testEditChangesChosenField() {
    Card c = card("casa", "Haus", 3);
    std::istringstream in("das Haus\n");
    std::ostringstream out;
    CHECK(editCardField(c, 2, in, out) == EditOutcome::Changed);
    CHECK_EQ(c.translation, std::string("das Haus"));
    CHECK_EQ(c.foreignWord, std::string("casa"));
    CHECK_EQ(c.box, 3);
}

void testEditInvalidChoiceChangesNothing() {
    Card c = card("casa", "Haus", 3);
    std::istringstream in("unused\n");
    std::ostringstream out;
    CHECK(editCardField(c, 9, in, out) == EditOutcome::InvalidChoice);
    CHECK_EQ(c.translation, std::string("Haus"));
}

void testAddNewCardAppendsCard() {
    std::vector<Card> cards;
    std::istringstream in("gato\ndie Katze\nfeminine\nEl gato duerme.\n");
    std::ostringstream out;
    CHECK(addNewCard(cards, in, out));
    CHECK_EQ(cards.size(), 1u);
    CHECK_EQ(cards[0].foreignWord, std::string("gato"));
    CHECK_EQ(cards[0].exampleSentence, std::string("El gato duerme."));
}

// KI-3: end of input during a quiz cancels it; the unanswered word keeps its box.
void testQuizEndOfInputKeepsUnansweredBoxes() {
    std::vector<Card> cards = {card("casa", "Haus", 3), card("perro", "Hund", 3)};
    std::istringstream in("Haus\n");  // input ends before the second answer
    std::ostringstream out;
    const QuizSummary summary = runQuiz(cards, {0, 1}, in, out);
    CHECK_EQ(cards[0].box, 4);  // answered correctly before the end
    CHECK_EQ(cards[1].box, 3);  // not graded
    CHECK_EQ(summary.answered, 1u);
    CHECK_EQ(summary.correct, 1u);

    std::istringstream afterHint("?\n");  // ends right after asking for a hint
    const QuizSummary second = runQuiz(cards, {1}, afterHint, out);
    CHECK_EQ(cards[1].box, 3);
    CHECK_EQ(second.answered, 0u);
}

// KI-3: end of input while editing a field cancels the edit; the card stays unchanged.
void testEditEndOfInputKeepsCard() {
    Card c = card("perro", "Hund", 3);
    std::istringstream in("");
    std::ostringstream out;
    CHECK(editCardField(c, 2, in, out) != EditOutcome::Changed);
    CHECK_EQ(c.translation, std::string("Hund"));
}

// KI-3: end of input while adding a word adds nothing.
void testAddEndOfInputAddsNothing() {
    std::vector<Card> cards;
    std::istringstream in("gato\ndie Katze\n");  // hint and sentence missing
    std::ostringstream out;
    CHECK(!addNewCard(cards, in, out));
    CHECK(cards.empty());
}

} // namespace

int main() {
    testQuizGradesEveryAnswer();
    testQuizHintDoesNotCountAsAnswer();
    testQuizWithoutQuestionsReadsNothing();
    testEditChangesChosenField();
    testEditInvalidChoiceChangesNothing();
    testAddNewCardAppendsCard();
    testQuizEndOfInputKeepsUnansweredBoxes();
    testEditEndOfInputKeepsCard();
    testAddEndOfInputAddsNothing();
    return test_support::summary();
}
