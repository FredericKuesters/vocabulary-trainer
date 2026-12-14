// Tests for src/Presentation/GrammarQuizDialog.* (fixed tasks, so the order is known)
#include "Presentation/GrammarQuizDialog.h"
#include "test_profiles.h"
#include "test_support.h"

#include <sstream>

namespace {

const LanguageProfile kSpanish = test_profiles::shipped("es");

GrammarPack pack() {
    GrammarPack result;
    result.folder = "02_ser_estar";
    result.title = "ser und estar";
    result.rule = "ser für Dauerhaftes, estar für Ort und Zustand.";
    result.formsHeader = {"ser", "estar"};
    result.forms = {{"yo", {"soy", "estoy"}}, {"tú", {"eres", "estás"}}};
    return result;
}

const GrammarExercise kRecognize{"se_0001", GrammarStage::Recognize, "La sopa {está} fría.", "", {"es", "está"}, "",
                                 "Die Suppe ist kalt.", "Zustand → estar", {"w_1"}};
const GrammarExercise kTwoGaps{"se_0002", GrammarStage::Complete, "Nosotros habl{amos} y {somos | estamos} aquí.",
                               "hablar, ser", {}, "", "Wir sprechen und sind hier.", "nosotros → -amos, somos", {"w_1"}};
const GrammarExercise kApply{"se_0003", GrammarStage::Apply, "Wo ist das Bad?", "", {}, "¿Dónde está el baño?", "",
                             "Ort → estar", {"w_1"}};

GrammarTask task(const GrammarExercise& exercise) {
    return {std::nullopt, &exercise};
}

GrammarTask formTask() {
    return {FormItem{"ser_estar_form_2_1", "ser", "tú", "eres", {"soy", "eres", "es", "son"}}, nullptr};
}

struct Run {
    std::string out;
    StudySummary summary;
};

Run run(const std::vector<GrammarTask>& tasks, ProgressMap& progress, const std::string& input) {
    std::istringstream in(input);
    std::ostringstream out;
    const StudySummary summary = runGrammarQuiz(tasks, pack(), progress, kSpanish, in, out);
    return {out.str(), summary};
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

void testFormsTable() {
    std::ostringstream out;
    showFormsTable(pack(), out);
    CHECK_EQ(out.str(), std::string("       ser    estar\n  yo   soy    estoy\n  tú   eres   estás\n"));
    GrammarPack uneven = pack();
    uneven.forms.push_back({"nosotros", {"somos", "estamos"}});
    std::ostringstream wide;
    showFormsTable(uneven, wide);
    CHECK_EQ(wide.str(), std::string("             ser     estar\n  yo         soy     estoy\n  tú         eres    estás\n"
                                     "  nosotros   somos   estamos\n"));  // aligned, no spaces at the line ends
    std::ostringstream none;
    showFormsTable(GrammarPack{}, none);
    CHECK(none.str().empty());
}

void testFormTask() {
    ProgressMap progress;
    const Run r = run({formTask()}, progress, "?\n2\n");
    CHECK(contains(r.out, "Form: ser - tú -> ?\n1. soy   2. eres   3. es   4. son\n"));
    CHECK(contains(r.out, "[Rule] ser für Dauerhaftes, estar für Ort und Zustand.\n       ser    estar\n"));
    CHECK(contains(r.out, "Correct! tú eres\n-> ser: tú -> eres\n"));
    CHECK_EQ(boxOf(progress, "ser_estar_form_2_1"), 1);
}

void testRecognizeShowsTranslationAndExplanation() {
    ProgressMap progress;
    const Run r = run({task(kRecognize)}, progress, "3\n1\n");
    CHECK(contains(r.out, "Choose: La sopa ___ fría.\n        (Die Suppe ist kalt.)\n1. es   2. está\n"));
    CHECK(contains(r.out, "[Error] Please type a number from 1 to 2."));
    CHECK(contains(r.out, "Wrong. La sopa está fría.\n-> Zustand → estar\n"));
    CHECK_EQ(boxOf(progress, "se_0001"), 0);
}

void testCompleteMarksTheWrongGap() {
    ProgressMap progress;
    const Run wrong = run({task(kTwoGaps)}, progress, "amos\nson\n");
    CHECK(contains(wrong.out, "Complete: Nosotros habl___ y ___ aquí.  [hablar, ser]\n          (Wir sprechen und sind hier.)\n"));
    CHECK(contains(wrong.out, "Gap 1 of 2 (Spanish) [? for the rule]: "));
    CHECK(contains(wrong.out, "Wrong. Nosotros hablamos y somos aquí.\nGap 2: »son« -> somos\n-> nosotros → -amos, somos\n"));
    CHECK(!contains(wrong.out, "Gap 1: "));
    const Run right = run({task(kTwoGaps)}, progress, "amos\nestamos\n");
    CHECK(contains(right.out, "Correct! Nosotros hablamos y somos aquí.\n-> nosotros"));
}

void testApplyMarksTheWrongWords() {
    ProgressMap progress;
    const Run wrong = run({task(kApply)}, progress, "donde es el baño\n");
    CHECK(contains(wrong.out, "Translate: Wo ist das Bad?\nYour answer (Spanish) [? for the rule]: "));
    CHECK(contains(wrong.out, "Wrong.\nYour answer: »donde« »es« el baño\nCorrect:     ¿»Dónde« »está« el baño?\n-> Ort → estar\n"));
    const Run right = run({task(kApply)}, progress, "dónde está el baño\n");
    CHECK(contains(right.out, "Correct! ¿Dónde está el baño?\n-> Ort → estar\n"));
}

void testJumpAndEndOfInput() {
    ProgressMap progress;
    const Run jump = run({task(kRecognize), task(kTwoGaps)}, progress, "2\namos\n/m\n");
    CHECK(jump.summary.jump == Jump::MainMenu);
    CHECK_EQ(jump.summary.answered, 1u);
    CHECK(progress.count("se_0002") == 0);
    const Run ended = run({formTask()}, progress, "");
    CHECK(ended.summary.cancelled);
    CHECK(progress.count("ser_estar_form_2_1") == 0);
    CHECK(run({}, progress, "").out.empty());
}

} // namespace

int main() {
    testFormsTable();
    testFormTask();
    testRecognizeShowsTranslationAndExplanation();
    testCompleteMarksTheWrongGap();
    testApplyMarksTheWrongWords();
    testJumpAndEndOfInput();
    return test_support::summary();
}
