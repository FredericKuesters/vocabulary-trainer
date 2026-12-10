// Tests for src/Engine/LevelNavigation.* (targets of the level and chapter jumps)
#include "Engine/LevelNavigation.h"
#include "test_support.h"

namespace {

// A1: family, food, animals; A2: family, colors (positions 1-5).
LevelChain sampleChain() {
    return {
        LevelChapter{"A1", "family", {}, {}}, LevelChapter{"A1", "food", {}, {}},
        LevelChapter{"A1", "animals", {}, {}}, LevelChapter{"A2", "family", {}, {}},
        LevelChapter{"A2", "colors", {}, {}},
    };
}

void testJumpChapterUsesRememberedUnlockedChapter() {
    const LevelChain chain = sampleChain();
    CHECK_EQ(jumpChapter(chain, 4, ChapterRef{"A1", "food"}), 2u);
    CHECK_EQ(jumpChapter(chain, 4, ChapterRef{"A2", "family"}), 4u);  // exactly the last unlocked
}

void testJumpChapterFallsBackToHighestUnlocked() {
    const LevelChain chain = sampleChain();
    CHECK_EQ(jumpChapter(chain, 3, std::nullopt), 3u);                    // nothing remembered
    CHECK_EQ(jumpChapter(chain, 3, ChapterRef{"A2", "colors"}), 3u);      // remembered but locked
    CHECK_EQ(jumpChapter(chain, 3, ChapterRef{"B1", "travel"}), 3u);      // not in this chain
}

void testJumpChapterStaysInsideTheChain() {
    const LevelChain chain = sampleChain();
    CHECK_EQ(jumpChapter(chain, 0, std::nullopt), 1u);   // first chapter is always free
    CHECK_EQ(jumpChapter(chain, 99, std::nullopt), 5u);
    CHECK_EQ(jumpChapter({}, 3, ChapterRef{"A1", "family"}), 0u);
}

void testJumpLevel() {
    const LevelChain chain = sampleChain();
    CHECK_EQ(jumpLevel(chain, 5, "A1"), std::string("A1"));  // remembered and unlocked
    CHECK_EQ(jumpLevel(chain, 4, "A2"), std::string("A2"));  // first A2 chapter unlocked
    CHECK_EQ(jumpLevel(chain, 3, "A2"), std::string("A1"));  // A2 still locked
    CHECK_EQ(jumpLevel(chain, 4, ""), std::string("A2"));    // nothing remembered
    CHECK_EQ(jumpLevel(chain, 2, "C2"), std::string("A1"));  // unknown level
    CHECK_EQ(jumpLevel(chain, 0, ""), std::string("A1"));
    CHECK_EQ(jumpLevel(chain, 99, ""), std::string("A2"));
    CHECK_EQ(jumpLevel({}, 3, "A1"), std::string(""));
}

} // namespace

int main() {
    testJumpChapterUsesRememberedUnlockedChapter();
    testJumpChapterFallsBackToHighestUnlocked();
    testJumpChapterStaysInsideTheChain();
    testJumpLevel();
    return test_support::summary();
}
