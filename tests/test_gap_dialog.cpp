// Tests for src/Presentation/GapQuizDialog.* (fixed items, so the choice order is known)
#include "Presentation/GapQuizDialog.h"
#include "test_profiles.h"
#include "test_support.h"

#include <sstream>

namespace {

const LanguageProfile kSpanish = test_profiles::shipped("es");

GapItem choiceItem() {
    GapItem item;
    item.id = "verbs_0001";
    item.sentence = parseGapText("{Soy} profesora.").text;
    item.answers = {"Soy"};
    item.cue = "sein";
    item.cueContext = "dauerhaft";
    item.hint = "unregelmäßig";
    item.mode = GapMode::Choice;
    item.choices = {"Tengo", "Soy", "Estoy", "Voy"};
    return item;
}

GapItem typingItem() {
    GapItem item;
    item.id = "verbs_0057";
    item.sentence = parseGapText("{Tráeme | Mándame} un vaso de agua.").text;
    item.answers = {"Tráeme", "Mándame"};
    item.cue = "bringen";
    item.mode = GapMode::Typing;
    return item;
}

struct Run {
    std::string out;
    StudySummary summary;
};

Run run(const std::vector<GapItem>& items, ProgressMap& progress, const std::string& input) {
    std::istringstream in(input);
    std::ostringstream out;
    const StudySummary summary = runGapQuiz(items, progress, kSpanish, in, out);
    return {out.str(), summary};
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

void testChoiceQuestionLayout() {
    ProgressMap progress;
    const Run r = run({choiceItem()}, progress, "2\n");
    CHECK(contains(r.out, "[/q] Quit  [/m] Main menu  [/l] Level  [/c] Chapter"));
    CHECK(contains(r.out, "Sentence: ___ profesora.\nWord: sein (dauerhaft)\n1. Tengo   2. Soy   3. Estoy   4. Voy\n"));
    CHECK(contains(r.out, "Your choice (1-4) [? for a hint]: "));
    CHECK(contains(r.out, "Correct!\nSentence: Soy profesora."));
    CHECK_EQ(r.summary.correct, 1u);
    CHECK_EQ(boxOf(progress, "verbs_0001"), 1);
}

void testWrongChoiceAndInvalidInput() {
    ProgressMap progress{{"verbs_0001", 1}};
    const Run r = run({choiceItem()}, progress, "?\n0\n5\nsoy\n 3 \n");
    CHECK(contains(r.out, "[Hint] unregelmäßig"));
    CHECK_EQ(r.summary.answered, 1u);  // 0, 5 and a typed word are no valid choices
    CHECK(contains(r.out, "[Error] Please type a number from 1 to 4."));
    CHECK(contains(r.out, "Wrong. Correct answer: Soy"));
    CHECK_EQ(boxOf(progress, "verbs_0001"), 1);  // wrong -> box 1
}

void testTypingWithAlternativesAndAccents() {
    ProgressMap progress{{"verbs_0057", 2}};
    const Run almost = run({typingItem()}, progress, "traeme\n");
    CHECK(contains(almost.out, "Your answer (Spanish) [? for a hint]: "));
    CHECK(contains(almost.out, "Sentence: ___ un vaso de agua."));
    CHECK(contains(almost.out, "Almost - check the accents. Correct answer: Tráeme (also accepted: Mándame)"));
    CHECK(contains(almost.out, "[Hint]") == false);
    CHECK_EQ(almost.summary.almost, 1u);
    CHECK_EQ(boxOf(progress, "verbs_0057"), 1);  // an accent mistake counts as wrong

    const Run other = run({typingItem()}, progress, "mándame\n");
    CHECK(contains(other.out, "Correct!\nSentence: Tráeme un vaso de agua."));
    CHECK_EQ(boxOf(progress, "verbs_0057"), 2);
}

void testHintWithoutText() {
    ProgressMap progress;
    const Run r = run({typingItem()}, progress, "?\nx\n");
    CHECK(contains(r.out, "[Hint] No hint available."));
}

void testJumpAndEndOfInputGradeNothing() {
    ProgressMap progress;
    const Run jump = run({choiceItem(), typingItem()}, progress, "2\n/L\n");
    CHECK(jump.summary.jump == Jump::Level);
    CHECK_EQ(jump.summary.answered, 1u);
    CHECK(progress.count("verbs_0057") == 0);

    const Run ended = run({typingItem()}, progress, "");
    CHECK(ended.summary.cancelled);
    CHECK_EQ(ended.summary.answered, 0u);
    CHECK(progress.count("verbs_0057") == 0);
}

void testNoItemsPrintsNothing() {
    ProgressMap progress;
    CHECK(run({}, progress, "").out.empty());
}

} // namespace

int main() {
    testChoiceQuestionLayout();
    testWrongChoiceAndInvalidInput();
    testTypingWithAlternativesAndAccents();
    testHintWithoutText();
    testJumpAndEndOfInputGradeNothing();
    testNoItemsPrintsNothing();
    return test_support::summary();
}
