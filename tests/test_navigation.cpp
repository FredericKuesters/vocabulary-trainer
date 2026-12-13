// Tests for the menu shortcuts in src/Presentation/Navigation.*
#include "Presentation/Navigation.h"
#include "test_support.h"

#include <sstream>

namespace {

void testParseJumpKnowsAllShortcuts() {
    CHECK(parseJump("q") == Jump::Quit);
    CHECK(parseJump("m") == Jump::MainMenu);
    CHECK(parseJump("l") == Jump::Level);
    CHECK(parseJump("c") == Jump::Chapter);
}

void testParseJumpIgnoresCaseAndSpaces() {
    CHECK(parseJump("Q") == Jump::Quit);
    CHECK(parseJump("  C  ") == Jump::Chapter);
    CHECK(parseJump("\tl\r") == Jump::Level);  // Windows line ending
}

void testParseJumpRejectsEverythingElse() {
    CHECK(!parseJump(""));
    CHECK(!parseJump("   "));
    CHECK(!parseJump("qq"));
    CHECK(!parseJump("quit"));
    CHECK(!parseJump("q m"));
    CHECK(!parseJump("x"));
    CHECK(!parseJump("0"));
    CHECK(!parseJump("/q"));  // the quiz prefix is not a menu shortcut
    CHECK(!parseJump("?"));
}

void testJumpBarListsAllShortcuts() {
    CHECK_EQ(jumpBar(), std::string("[q] Quit  [m] Main menu  [l] Level  [c] Chapter"));
}

void testParseQuizJumpNeedsThePrefix() {
    CHECK(parseQuizJump("/q") == Jump::Quit);
    CHECK(parseQuizJump("/M") == Jump::MainMenu);
    CHECK(parseQuizJump("  /l ") == Jump::Level);
    CHECK(parseQuizJump("/c\r") == Jump::Chapter);
    CHECK(!parseQuizJump("q"));      // a plain letter is an answer in the quiz
    CHECK(!parseQuizJump("c"));
    CHECK(!parseQuizJump(""));
    CHECK(!parseQuizJump("/"));
    CHECK(!parseQuizJump("//q"));
    CHECK(!parseQuizJump("/ q"));
    CHECK(!parseQuizJump("/qq"));
    CHECK(!parseQuizJump("/x"));
    CHECK(!parseQuizJump("q/"));
    CHECK(!parseQuizJump("/?"));
}

void testJumpBarWithQuizPrefix() {
    CHECK_EQ(jumpBar("/"), std::string("[/q] Quit  [/m] Main menu  [/l] Level  [/c] Chapter"));
}

void testReadMenuChoiceReturnsNumberOrJump() {
    std::istringstream in("3\n0\nM\n");
    std::ostringstream out;
    const MenuChoice first = readMenuChoice(in, out);
    CHECK(first.jump == Jump::None);
    CHECK_EQ(first.number, 3);
    const MenuChoice second = readMenuChoice(in, out);
    CHECK(second.jump == Jump::None);
    CHECK_EQ(second.number, 0);
    CHECK(readMenuChoice(in, out).jump == Jump::MainMenu);
    CHECK(out.str().empty());
}

void testReadMenuChoiceAsksAgainAfterInvalidInput() {
    std::istringstream in("abc\n\n-1\nqq\nl\n");
    std::ostringstream out;
    CHECK(readMenuChoice(in, out).jump == Jump::Level);
    const std::string message = "[Error] Invalid input! Please enter a number or q, m, l, c: ";
    std::size_t count = 0;
    for (std::size_t pos = out.str().find(message); pos != std::string::npos; pos = out.str().find(message, pos + 1)) {
        ++count;
    }
    CHECK_EQ(count, 4u);
}

// KI-2 (ported from readMenuNumber): invalid input must not block the menu.
void testInvalidInputNeverBlocksTheMenu() {
    std::ostringstream out;
    std::istringstream mixed("3abc\n5\n");
    CHECK_EQ(readMenuChoice(mixed, out).number, 5);
    std::istringstream symbols("x\n?\n4\n");
    CHECK_EQ(readMenuChoice(symbols, out).number, 4);
}

void testEndOfInputMeansQuit() {
    std::ostringstream out;
    std::istringstream empty("");
    CHECK(readMenuChoice(empty, out).jump == Jump::Quit);

    std::istringstream onlyInvalid("abc\nxyz\n");
    CHECK(readMenuChoice(onlyInvalid, out).jump == Jump::Quit);

    std::istringstream lastLineWithoutBreak("c");
    CHECK(readMenuChoice(lastLineWithoutBreak, out).jump == Jump::Chapter);
}

void testReadMenuChoiceConsumesWholeLine() {
    std::istringstream in("  2  \nq\n");
    std::ostringstream out;
    CHECK_EQ(readMenuChoice(in, out).number, 2);
    CHECK(readMenuChoice(in, out).jump == Jump::Quit);
}

} // namespace

int main() {
    testParseJumpKnowsAllShortcuts();
    testParseJumpIgnoresCaseAndSpaces();
    testParseJumpRejectsEverythingElse();
    testJumpBarListsAllShortcuts();
    testParseQuizJumpNeedsThePrefix();
    testJumpBarWithQuizPrefix();
    testReadMenuChoiceReturnsNumberOrJump();
    testReadMenuChoiceAsksAgainAfterInvalidInput();
    testInvalidInputNeverBlocksTheMenu();
    testEndOfInputMeansQuit();
    testReadMenuChoiceConsumesWholeLine();
    return test_support::summary();
}
