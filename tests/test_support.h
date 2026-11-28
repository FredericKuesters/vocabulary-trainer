// Minimal test helpers without external dependencies.
// Usage: call CHECK / CHECK_EQ inside a test, end main() with
// `return test_support::summary();`
#ifndef VOCABULARY_TRAINER_TEST_SUPPORT_H
#define VOCABULARY_TRAINER_TEST_SUPPORT_H

#include <iostream>

namespace test_support {

inline int& failures() {
    static int count = 0;
    return count;
}

inline int& checks() {
    static int count = 0;
    return count;
}

inline void record(bool passed, const char* expression, const char* file, int line) {
    ++checks();
    if (!passed) {
        ++failures();
        std::cerr << file << ":" << line << ": CHECK failed: " << expression << "\n";
    }
}

inline int summary() {
    std::cout << checks() - failures() << "/" << checks() << " checks passed\n";
    return failures() == 0 ? 0 : 1;
}

} // namespace test_support

#define CHECK(expr) test_support::record(static_cast<bool>(expr), #expr, __FILE__, __LINE__)
#define CHECK_EQ(actual, expected) \
    test_support::record((actual) == (expected), #actual " == " #expected, __FILE__, __LINE__)

#endif // VOCABULARY_TRAINER_TEST_SUPPORT_H
