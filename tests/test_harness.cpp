// Verifies that the test helpers count passed and failed checks correctly.
#include "test_support.h"

int main() {
    CHECK(true);
    CHECK_EQ(1 + 1, 2);

    // A failing check must be counted; reset afterwards so this test passes.
    const int failuresBefore = test_support::failures();
    std::cerr << "(expected failure follows)\n";
    CHECK_EQ(1, 2);
    const bool failureCounted = test_support::failures() == failuresBefore + 1;
    test_support::failures() = failuresBefore;
    CHECK(failureCounted);

    CHECK_EQ(test_support::checks(), 4);
    return test_support::summary();
}
