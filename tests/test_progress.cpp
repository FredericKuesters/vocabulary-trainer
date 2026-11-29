// Tests for src/Engine/Progress.*
#include "Engine/Progress.h"
#include "test_support.h"

#include <cmath>

namespace {

bool near(double actual, double expected) {
    return std::fabs(actual - expected) < 1e-9;
}

void testUnknownIdIsNewWord() {
    const ProgressMap progress;
    CHECK_EQ(boxOf(progress, "food_0001"), 0);
}

void testStoredBoxesAreClamped() {
    const ProgressMap progress = {{"a", 9}, {"b", -2}, {"c", 4}};
    CHECK_EQ(boxOf(progress, "a"), 6);
    CHECK_EQ(boxOf(progress, "b"), 0);
    CHECK_EQ(boxOf(progress, "c"), 4);
}

void testRecordAnswerUsesLeitnerRule() {
    ProgressMap progress;
    recordAnswer(progress, "a", false);
    CHECK_EQ(boxOf(progress, "a"), 0);  // new word stays new
    recordAnswer(progress, "a", true);
    recordAnswer(progress, "a", true);
    CHECK_EQ(boxOf(progress, "a"), 2);
    recordAnswer(progress, "a", false);
    CHECK_EQ(boxOf(progress, "a"), 1);
}

void testForgetProgress() {
    ProgressMap progress = {{"a", 3}, {"b", 2}};
    forgetProgress(progress, "a");
    forgetProgress(progress, "unknown");  // no effect
    CHECK_EQ(progress.size(), 1u);
    CHECK_EQ(boxOf(progress, "a"), 0);
}

void testProgressPercent() {
    const ProgressMap progress = {{"a", 6}, {"b", 3}, {"c", 0}};
    CHECK(near(progressPercent({}, progress), 0.0));
    CHECK(near(progressPercent({"a"}, progress), 100.0));
    CHECK(near(progressPercent({"a", "b"}, progress), 75.0));        // (6+3) / (2*6)
    CHECK(near(progressPercent({"a", "b", "c"}, progress), 50.0));   // (6+3+0) / (3*6)
    CHECK(near(progressPercent({"x", "y"}, progress), 0.0));         // all new
    CHECK(near(progressPercent({"a", "x"}, ProgressMap{{"a", 1}}), 100.0 / 12.0));
}

} // namespace

int main() {
    testUnknownIdIsNewWord();
    testStoredBoxesAreClamped();
    testRecordAnswerUsesLeitnerRule();
    testForgetProgress();
    testProgressPercent();
    return test_support::summary();
}
