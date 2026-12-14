#include "Engine/GapText.h"
#include "test_support.h"

namespace {

void testTextWithoutGapsIsOnePlainSegment() {
    const GapParseResult parsed = parseGapText("Mi madre cocina.");
    CHECK(parsed.ok);
    CHECK_EQ(parsed.text.segments.size(), 1u);
    CHECK(!parsed.text.segments.at(0).isGap);
    CHECK_EQ(gapCount(parsed.text), 0u);
    CHECK_EQ(filledText(parsed.text), std::string("Mi madre cocina."));
}

void testEmptyTextHasNoSegments() {
    const GapParseResult parsed = parseGapText("");
    CHECK(parsed.ok);
    CHECK(parsed.text.segments.empty());
    CHECK_EQ(blankedText(parsed.text), std::string(""));
}

void testOneGapAtTheStart() {
    const GapParseResult parsed = parseGapText("{Soy} profesora.");
    CHECK(parsed.ok);
    CHECK_EQ(gapCount(parsed.text), 1u);
    CHECK(parsed.text.segments.at(0).isGap);
    CHECK_EQ(parsed.text.segments.at(0).text, std::string("Soy"));
    CHECK_EQ(filledText(parsed.text), std::string("Soy profesora."));
    CHECK_EQ(blankedText(parsed.text), std::string("___ profesora."));
}

void testGapWithAlternatives() {
    const GapParseResult parsed = parseGapText("{Echo de menos | Extraño} a mi familia.");
    CHECK(parsed.ok);
    const GapSegment& gap = parsed.text.segments.at(0);
    CHECK_EQ(gap.answers.size(), 2u);
    CHECK_EQ(gap.answers.at(0), std::string("Echo de menos"));
    CHECK_EQ(gap.answers.at(1), std::string("Extraño"));
    CHECK_EQ(filledText(parsed.text), std::string("Echo de menos a mi familia."));
}

// Grammar packs: a gap inside a word and several gaps in one text.
void testGapInsideAWordAndSeveralGaps() {
    const GapParseResult parsed = parseGapText("Nosotros habl{amos} y ellos {son | están} aquí.");
    CHECK(parsed.ok);
    CHECK_EQ(gapCount(parsed.text), 2u);
    CHECK_EQ(blankedText(parsed.text, "..."), std::string("Nosotros habl... y ellos ... aquí."));
    CHECK_EQ(filledText(parsed.text), std::string("Nosotros hablamos y ellos son aquí."));
}

void testUtf8AroundGaps() {
    const GapParseResult parsed = parseGapText("¿{Qué} hora es? – Las {diez}.");
    CHECK(parsed.ok);
    CHECK_EQ(blankedText(parsed.text), std::string("¿___ hora es? – Las ___."));
}

void testBrokenMarksAreErrors() {
    CHECK(!parseGapText("{Soy profesora.").ok);
    CHECK(!parseGapText("Soy} profesora.").ok);
    CHECK(!parseGapText("{Soy {muy}} alta.").ok);
    CHECK(!parseGapText("{} profesora.").ok);
    CHECK(!parseGapText("{   } profesora.").ok);
    CHECK(!parseGapText("{Soy | } profesora.").ok);
    CHECK(!parseGapText("{ | Soy} profesora.").ok);
    CHECK_EQ(parseGapText("{Soy profesora.").error, std::string("'{' at position 1 is never closed"));
    CHECK_EQ(parseGapText("Soy} x").error, std::string("'}' at position 4 has no '{'"));
}

void testDisplayText() {
    CHECK_EQ(displayText("Mi madre cocina."), std::string("Mi madre cocina."));
    CHECK_EQ(displayText("Hoy {estoy} cansado."), std::string("Hoy estoy cansado."));
    CHECK_EQ(displayText("{Echo de menos | Extraño} a mi familia."), std::string("Echo de menos a mi familia."));
    CHECK_EQ(displayText("{broken"), std::string("{broken"));  // shown unchanged, the validator reports it
}

} // namespace

int main() {
    testTextWithoutGapsIsOnePlainSegment();
    testEmptyTextHasNoSegments();
    testOneGapAtTheStart();
    testGapWithAlternatives();
    testGapInsideAWordAndSeveralGaps();
    testUtf8AroundGaps();
    testBrokenMarksAreErrors();
    testDisplayText();
    return test_support::summary();
}
