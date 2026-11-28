// Tests for the stream based input helpers in src/Presentation/ConsoleInput.*
#include "Presentation/ConsoleInput.h"
#include "test_support.h"

#include <sstream>

namespace {

void testReadMenuNumberReadsValidNumber() {
    std::istringstream in("3\n");
    CHECK_EQ(readMenuNumber(in), 3);
}

void testReadTokenReadsOneWord() {
    std::istringstream in("  first second\n");
    CHECK_EQ(readToken(in), std::string("first"));
    CHECK_EQ(readToken(in), std::string("second"));
}

void testReadLineKeepsSpacesAndStopsAtLineBreak() {
    std::istringstream in("La casa es grande.\nnext\n");
    CHECK_EQ(readLine(in), std::string("La casa es grande."));
    CHECK_EQ(readLine(in), std::string("next"));
    CHECK_EQ(readLine(in), std::string(""));  // end of input
}

void testDiscardRestOfLine() {
    std::istringstream in("rest of line\nnext\n");
    discardRestOfLine(in);
    CHECK_EQ(readLine(in), std::string("next"));
}

void testReadNewCardReadsAllFields() {
    std::istringstream in("perro\nder Hund\nmasculine\nEl perro duerme.\n");
    std::ostringstream out;
    const Card card = readNewCard(in, out);
    CHECK_EQ(card.foreignWord, std::string("perro"));
    CHECK_EQ(card.translation, std::string("der Hund"));
    CHECK_EQ(card.hint, std::string("masculine"));
    CHECK_EQ(card.exampleSentence, std::string("El perro duerme."));
    CHECK_EQ(card.box, 1);
    CHECK(out.str().find("Foreign word: ") != std::string::npos);
}

// KI-1: after choosing "1. Add word" the first field must not be lost.
void testAddWordAfterMenuChoiceKeepsFirstField() {
    std::istringstream in("1\nnew\nNew\nhint\nsentence\n");
    std::ostringstream out;
    CHECK_EQ(readMenuNumber(in), 1);
    const Card card = readNewCard(in, out);
    CHECK_EQ(card.foreignWord, std::string("new"));
    CHECK_EQ(card.translation, std::string("New"));
    CHECK_EQ(card.hint, std::string("hint"));
    CHECK_EQ(card.exampleSentence, std::string("sentence"));
}

void testReadMenuNumberConsumesRestOfLine() {
    std::istringstream in("3 extra\nnext\n");
    CHECK_EQ(readMenuNumber(in), 3);
    CHECK_EQ(readLine(in), std::string("next"));
}

} // namespace

int main() {
    testReadMenuNumberReadsValidNumber();
    testReadTokenReadsOneWord();
    testReadLineKeepsSpacesAndStopsAtLineBreak();
    testDiscardRestOfLine();
    testReadNewCardReadsAllFields();
    testAddWordAfterMenuChoiceKeepsFirstField();
    testReadMenuNumberConsumesRestOfLine();
    return test_support::summary();
}
