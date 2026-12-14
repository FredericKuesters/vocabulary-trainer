// Tests for the stream based input helpers (menu choices: test_navigation.cpp) in src/Presentation/ConsoleInput.*
#include "Presentation/ConsoleInput.h"
#include "test_support.h"

#include <optional>
#include <sstream>

namespace {

void testReadLineKeepsSpacesAndStopsAtLineBreak() {
    std::istringstream in("La casa es grande.\nnext\n");
    CHECK(readInputLine(in) == std::optional<std::string>("La casa es grande."));
    CHECK(readInputLine(in) == std::optional<std::string>("next"));
    CHECK(!readInputLine(in));  // end of input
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

void testParseChoice() {
    CHECK(parseChoice("1", 4) == std::optional<std::size_t>(1));
    CHECK(parseChoice(" 4 ", 4) == std::optional<std::size_t>(4));
    CHECK(!parseChoice("0", 4).has_value());
    CHECK(!parseChoice("5", 4).has_value());
    CHECK(!parseChoice("", 4).has_value());
    CHECK(!parseChoice("1a", 4).has_value());
    CHECK(!parseChoice("-1", 4).has_value());
    CHECK(!parseChoice("100", 200).has_value());  // at most two digits
    CHECK(!parseChoice("1", 0).has_value());
}

void testReadMenuTextTrimsAndDetectsEnd() {
    std::istringstream in("  q  \n\n");
    CHECK(readMenuText(in) == std::optional<std::string>("q"));
    CHECK(readMenuText(in) == std::optional<std::string>(""));
    CHECK(!readMenuText(in));
}

} // namespace

int main() {
    testParseChoice();
    testReadLineKeepsSpacesAndStopsAtLineBreak();
    testParseNumber();
    testReadMenuTextTrimsAndDetectsEnd();
    return test_support::summary();
}
