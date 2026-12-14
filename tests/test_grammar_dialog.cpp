// Tests for src/Presentation/GrammarQuizDialog.* (fixed exercises, so the order is known)
#include "Presentation/GrammarQuizDialog.h"
#include "test_profiles.h"
#include "test_support.h"

#include <sstream>

namespace {

const LanguageProfile kSpanish = test_profiles::shipped("es");
const std::string kRule = "ser für Dauerhaftes, estar für Ort und Zustand.";

const GrammarExercise kRecognize{"se_0001", GrammarStage::Recognize, "La sopa {está} fría.", "", {"es", "está"}, ""};
const GrammarExercise kTwoGaps{"se_0002", GrammarStage::Complete, "Nosotros habl{amos} y {somos | estamos} aquí.",
                               "hablar, ser", {}, ""};
const GrammarExercise kApply{"se_0003", GrammarStage::Apply, "Ich bin Lehrerin.", "", {},
                             "Soy profesora. | Yo soy profesora."};

struct Run {
    std::string out;
    StudySummary summary;
};

Run run(const std::vector<const GrammarExercise*>& exercises, ProgressMap& progress, const std::string& input) {
    std::istringstream in(input);
    std::ostringstream out;
    const StudySummary summary = runGrammarQuiz(exercises, kRule, progress, kSpanish, in, out);
    return {out.str(), summary};
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

void testRecognizeWithRuleAndInvalidInput() {
    ProgressMap progress;
    const Run r = run({&kRecognize}, progress, "?\n3\nestá\n2\n");
    CHECK(contains(r.out, "[/q] Quit  [/m] Main menu  [/l] Level  [/c] Chapter"));
    CHECK(contains(r.out, "Choose: La sopa ___ fría.\n1. es   2. está\n"));
    CHECK(contains(r.out, "[Rule] " + kRule));
    CHECK(contains(r.out, "[Error] Please type a number from 1 to 2."));
    CHECK(contains(r.out, "Correct! La sopa está fría."));
    CHECK_EQ(r.summary.answered, 1u);
    CHECK_EQ(boxOf(progress, "se_0001"), 1);
}

void testCompleteAsksEveryGap() {
    ProgressMap progress;
    const Run right = run({&kTwoGaps}, progress, "amos\nestamos\n");
    CHECK(contains(right.out, "Complete: Nosotros habl___ y ___ aquí.  (hablar, ser)"));
    CHECK(contains(right.out, "Gap 1 of 2 (Spanish) [? for the rule]: "));
    CHECK(contains(right.out, "Gap 2 of 2 (Spanish) [? for the rule]: "));
    CHECK(contains(right.out, "Correct! Nosotros hablamos y somos aquí."));
    CHECK_EQ(boxOf(progress, "se_0002"), 1);

    const Run wrong = run({&kTwoGaps}, progress, "amos\nson\n");
    CHECK(contains(wrong.out, "Wrong. Correct: Nosotros hablamos y somos aquí."));
    CHECK_EQ(boxOf(progress, "se_0002"), 1);  // wrong -> box 1
}

void testApplyWithAlternativesAndAccents() {
    ProgressMap progress;
    const Run r = run({&kApply}, progress, "yo soy profesora\n");
    CHECK(contains(r.out, "Translate: Ich bin Lehrerin.\nYour answer (Spanish) [? for the rule]: "));
    CHECK(contains(r.out, "Correct! Soy profesora. (also accepted: Yo soy profesora.)"));
    const GrammarExercise hotel{"se_0004", GrammarStage::Apply, "Wo ist das Hotel?", "", {}, "¿Dónde está el hotel?"};
    const Run almost = run({&hotel}, progress, "donde esta el hotel\n");
    CHECK(contains(almost.out, "Almost - check the accents. Correct: ¿Dónde está el hotel?"));
    CHECK_EQ(almost.summary.almost, 1u);
    CHECK_EQ(boxOf(progress, "se_0004"), 0);  // counts as wrong, box 0 stays 0
}

void testJumpAndEndOfInput() {
    ProgressMap progress;
    const Run jump = run({&kRecognize, &kTwoGaps}, progress, "2\namos\n/m\n");  // jump in the middle of the gaps
    CHECK(jump.summary.jump == Jump::MainMenu);
    CHECK_EQ(jump.summary.answered, 1u);
    CHECK(progress.count("se_0002") == 0);

    const Run ended = run({&kApply}, progress, "");
    CHECK(ended.summary.cancelled);
    CHECK(progress.count("se_0003") == 0);
    CHECK(run({}, progress, "").out.empty());
}

} // namespace

int main() {
    testRecognizeWithRuleAndInvalidInput();
    testCompleteAsksEveryGap();
    testApplyWithAlternativesAndAccents();
    testJumpAndEndOfInput();
    return test_support::summary();
}
