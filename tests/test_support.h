// Minimal test helpers without external dependencies.
// Usage: call CHECK / CHECK_EQ inside a test, end main() with
// `return test_support::summary();`
#ifndef VOCABULARY_TRAINER_TEST_SUPPORT_H
#define VOCABULARY_TRAINER_TEST_SUPPORT_H

#include <filesystem>
#include <iostream>
#include <random>
#include <string>

namespace test_support {

// Creates a unique temporary directory and deletes it (with all contents) on destruction.
class TempDir {
public:
    TempDir() {
        std::random_device rd;
        path_ = std::filesystem::temp_directory_path() /
                ("vokabel_trainer_test_" + std::to_string(rd()) + std::to_string(rd()));
        std::filesystem::create_directories(path_);
    }
    ~TempDir() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    const std::filesystem::path& path() const { return path_; }

private:
    std::filesystem::path path_;
};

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
