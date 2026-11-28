// Tests for the Leitner rule in src/Engine/Leitner.*
#include "Engine/Leitner.h"
#include "test_support.h"

namespace {

void testCorrectAnswerMovesUpOneBox() {
    CHECK_EQ(nextBox(0, true), 1);
    CHECK_EQ(nextBox(1, true), 2);
    CHECK_EQ(nextBox(5, true), 6);
}

void testBox6StaysOnCorrectAnswer() {
    CHECK_EQ(nextBox(kMaxBox, true), kMaxBox);
}

void testWrongAnswerResetsToBox1() {
    CHECK_EQ(nextBox(1, false), kRelearnBox);
    CHECK_EQ(nextBox(4, false), kRelearnBox);
    CHECK_EQ(nextBox(6, false), kRelearnBox);
}

void testWrongAnswerInBox0StaysInBox0() {
    CHECK_EQ(nextBox(kNewBox, false), kNewBox);
}

void testOutOfRangeBoxesAreClamped() {
    CHECK_EQ(nextBox(-3, true), 1);
    CHECK_EQ(nextBox(-3, false), 0);
    CHECK_EQ(nextBox(9, true), 6);
    CHECK_EQ(nextBox(9, false), 1);
}

} // namespace

int main() {
    testCorrectAnswerMovesUpOneBox();
    testBox6StaysOnCorrectAnswer();
    testWrongAnswerResetsToBox1();
    testWrongAnswerInBox0StaysInBox0();
    testOutOfRangeBoxesAreClamped();
    return test_support::summary();
}
