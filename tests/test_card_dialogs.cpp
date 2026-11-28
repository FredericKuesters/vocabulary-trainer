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

} // namespace

int main() {
    testQuizGradesEveryAnswer();
    testQuizHintDoesNotCountAsAnswer();
    testQuizWithoutQuestionsReadsNothing();
    testEditChangesChosenField();
    testEditInvalidChoiceChangesNothing();
    testAddNewCardAppendsCard();
    return test_support::summary();
}
