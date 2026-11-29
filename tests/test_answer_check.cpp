// Tests for src/Engine/Utf8Text.* and src/Engine/AnswerCheck.*
#include "Engine/AnswerCheck.h"
#include "Engine/Utf8Text.h"
#include "test_profiles.h"
#include "test_support.h"

namespace {

// The shipped profiles must reproduce the rules that were hard-coded before.
const LanguageProfile German = test_profiles::shipped("de");
const LanguageProfile Spanish = test_profiles::shipped("es");
constexpr auto Correct = AnswerResult::Correct;
constexpr auto Almost = AnswerResult::AlmostCorrect;
constexpr auto Wrong = AnswerResult::Wrong;

std::string lower(const std::string& text) {
    return encodeUtf8(toLowerLatin(decodeUtf8(text)));
}

void testUtf8RoundTripAndLowercase() {
    const std::string text = "Ärger Öl Übung ß ÁÉÍÓÚÑ ¿Qué? €";
    CHECK_EQ(encodeUtf8(decodeUtf8(text)), text);
    CHECK_EQ(lower("ÄÖÜ ÁÉÍÓÚÑ HAUS"), std::string("äöü áéíóúñ haus"));
    CHECK_EQ(lower("×"), std::string("×"));  // multiplication sign is not a letter
    CHECK_EQ(lower("ŒUVRE ŁÓDŹ ČEŠKÁ ŐZ Ÿ İ"), std::string("œuvre łódź češká őz ÿ i"));  // Latin Extended-A
    CHECK_EQ(lower("œ ł ı ĸ ſ"), std::string("œ ł ı ĸ ſ"));  // already lower case or without pair
    CHECK_EQ(decodeUtf8("").size(), 0u);
}

void testUtf8InvalidBytesBecomeReplacement() {
    const std::u32string decoded = decodeUtf8(std::string("a\xFF" "b\xC3", 4));
    CHECK_EQ(decoded.size(), 4u);
    CHECK(decoded[1] == U'�');
    CHECK(decoded[3] == U'�');  // truncated sequence at the end
}

void testCollapseSpaces() {
    CHECK(collapseSpaces(U"  das   Haus \t") == U"das Haus");
    CHECK(collapseSpaces(U"   ").empty());
}

void testSplitAlternatives() {
    CHECK(splitAlternatives("das Auto | der Wagen") == std::vector<std::string>({"das Auto", "der Wagen"}));
    CHECK(splitAlternatives("das Haus") == std::vector<std::string>({"das Haus"}));
    CHECK(splitAlternatives(" a  |  b ") == std::vector<std::string>({"a", "b"}));
    CHECK(splitAlternatives("a |  | b") == std::vector<std::string>({"a", "b"}));
    CHECK(splitAlternatives("").empty());
}

void testBothLanguagesIgnoreCaseAndSpaces() {
    CHECK(checkAnswer("  DAS   haus ", "das Haus", German) == Correct);
    CHECK(checkAnswer("  LA   Casa ", "la casa", Spanish) == Correct);
    CHECK(checkAnswer("", "das Haus", German) == Wrong);
    CHECK(checkAnswer("   ", "la casa", Spanish) == Wrong);
}

void testEveryAlternativeCounts() {
    CHECK(checkAnswer("der Wagen", "das Auto | der Wagen", German) == Correct);
    CHECK(checkAnswer("auto", "das Auto | der Wagen", German) == Correct);
    CHECK(checkAnswer("el carro", "el coche | el carro", Spanish) == Correct);
    CHECK(checkAnswer("el bus", "el coche | el carro", Spanish) == Wrong);
}

void testGermanArticleDoesNotMatter() {
    CHECK(checkAnswer("Haus", "das Haus", German) == Correct);
    CHECK(checkAnswer("der Haus", "das Haus", German) == Correct);   // wrong article is ignored too
    CHECK(checkAnswer("ein Haus", "das Haus", German) == Correct);
    CHECK(checkAnswer("das Haus", "Haus", German) == Correct);
    CHECK(checkAnswer("das", "das", German) == Correct);             // a lone article stays a word
    CHECK(checkAnswer("dieses Haus", "das Haus", German) == Wrong);  // only real articles are removed
}

void testGermanUmlautSpellings() {
    CHECK(checkAnswer("Maedchen", "das Mädchen", German) == Correct);
    CHECK(checkAnswer("Strasse", "die Straße", German) == Correct);
    CHECK(checkAnswer("SCHÖN", "schoen", German) == Correct);
    CHECK(checkAnswer("Ubung", "die Übung", German) == Wrong);       // missing "e" is a different word
}

void testSpanishArticleCounts() {
    CHECK(checkAnswer("casa", "la casa", Spanish) == Wrong);
    CHECK(checkAnswer("el casa", "la casa", Spanish) == Wrong);
}

void testSpanishAccentsAreAlmostCorrect() {
    CHECK(checkAnswer("el cafe", "el café", Spanish) == Almost);
    CHECK(checkAnswer("el cáfe", "el café", Spanish) == Almost);     // misplaced accent
    CHECK(checkAnswer("el nino", "el niño", Spanish) == Almost);     // ñ counts like an accent
    CHECK(checkAnswer("el pinguino", "el pingüino", Spanish) == Almost);
    CHECK(checkAnswer("EL CAFÉ", "el café", Spanish) == Correct);
    CHECK(!countsAsCorrect(Almost));
    CHECK(countsAsCorrect(Correct));
}

void testBestResultOverAlternatives() {
    CHECK(checkAnswer("el nino", "el chico | el niño", Spanish) == Almost);
    CHECK(checkAnswer("el niño", "el nino | el niño", Spanish) == Correct);
}

} // namespace

int main() {
    testUtf8RoundTripAndLowercase();
    testUtf8InvalidBytesBecomeReplacement();
    testCollapseSpaces();
    testSplitAlternatives();
    testBothLanguagesIgnoreCaseAndSpaces();
    testEveryAlternativeCounts();
    testGermanArticleDoesNotMatter();
    testGermanUmlautSpellings();
    testSpanishArticleCounts();
    testSpanishAccentsAreAlmostCorrect();
    testBestResultOverAlternatives();
    return test_support::summary();
}
