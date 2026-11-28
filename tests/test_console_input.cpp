// Tests for the stream based input helpers in src/Presentation/ConsoleInput.*
#include "Presentation/ConsoleInput.h"
#include "test_support.h"

#include <optional>
#include <sstream>

namespace {

void testReadMenuNumberReadsValidNumber() {
    std::istringstream in("3\n");
    CHECK_EQ(readMenuNumber(in), 3);
}

void testReadLineKeepsSpacesAndStopsAtLineBreak() {
    std::istringstream in("La casa es grande.\nnext\n");
    CHECK(readInputLine(in) == std::optional<std::string>("La casa es grande."));
    CHECK(readInputLine(in) == std::optional<std::string>("next"));
    CHECK(!readInputLine(in));  // end of input
}

void testReadMenuNumberConsumesWholeLine() {
    std::istringstream in("3\nnext\n");
    CHECK_EQ(readMenuNumber(in), 3);
    CHECK(readInputLine(in) == std::optional<std::string>("next"));
}

// KI-2: invalid input must not block the menu; the next valid number is used.
void testInvalidMenuInputIsRejectedAndAskedAgain() {
    std::istringstream letters("abc\n2\n");
    CHECK_EQ(readMenuNumber(letters), 2);

    std::istringstream mixed("3abc\n5\n");
    CHECK_EQ(readMenuNumber(mixed), 5);

    std::istringstream twoInvalid("x\n?\n4\n");
    CHECK_EQ(readMenuNumber(twoInvalid), 4);
}

void testInvalidInputPrintsErrorEachTime() {
    std::istringstream in("abc\n\n9x\n7\n");
    std::ostringstream out;
    CHECK_EQ(readMenuNumber(in, out), 7);
    const std::string message = "[Error] Invalid input! Please enter a number: ";
    std::size_t count = 0;
    for (std::size_t pos = out.str().find(message); pos != std::string::npos; pos = out.str().find(message, pos + 1)) {
        ++count;
    }
    CHECK_EQ(count, 3u);
}

void testEndOfInputEndsMenuReading() {
    std::ostringstream out;
    std::istringstream empty("");
    CHECK_EQ(readMenuNumber(empty, out), kInputClosed);

    std::istringstream onlyInvalid("abc\nxyz\n");  // would loop forever before KI-2
    CHECK_EQ(readMenuNumber(onlyInvalid, out), kInputClosed);

    std::istringstream lastLineWithoutBreak("4");
    CHECK_EQ(readMenuNumber(lastLineWithoutBreak, out), 4);
}

void testParseNumber() {
    CHECK(parseNumber("0") == std::optional<int>(0));
    CHECK(parseNumber(" 12 ") == std::optional<int>(12));
    CHECK(parseNumber("\t6\r") == std::optional<int>(6));  // Windows line ending
    CHECK(!parseNumber(""));
    CHECK(!parseNumber("   "));
    CHECK(!parseNumber("-1"));
    CHECK(!parseNumber("+1"));
    CHECK(!parseNumber("3abc"));
    CHECK(!parseNumber("1 2"));
    CHECK(!parseNumber("99999999999999999999"));  // too large
}

void testReadMenuTextTrimsAndDetectsEnd() {
    std::istringstream in("  q  \n\n");
    CHECK(readMenuText(in) == std::optional<std::string>("q"));
    CHECK(readMenuText(in) == std::optional<std::string>(""));
    CHECK(!readMenuText(in));
}

} // namespace

int main() {
    testReadMenuNumberReadsValidNumber();
    testReadLineKeepsSpacesAndStopsAtLineBreak();
    testReadMenuNumberConsumesWholeLine();
    testInvalidMenuInputIsRejectedAndAskedAgain();
    testInvalidInputPrintsErrorEachTime();
    testEndOfInputEndsMenuReading();
    testParseNumber();
    testReadMenuTextTrimsAndDetectsEnd();
    return test_support::summary();
}
