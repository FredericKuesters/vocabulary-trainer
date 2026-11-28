// Tests for src/Engine/LevelRound.* (choosing round words, unlock news)
#include "Engine/LevelRound.h"
#include "test_support.h"

#include <algorithm>

namespace {

LevelChapter chapter(const std::string& level, const std::string& topic, std::size_t words) {
    LevelChapter c{level, topic, {}, {}};
    for (std::size_t w = 1; w <= words; ++w) {
        const std::string id = topic + "_" + std::to_string(w);
        c.nativeTerms.push_back(Term{id, "de" + id, "", "", ""});
        c.targetTerms.push_back(Term{id, "es" + id, "", "", ""});
    }
    return c;
}

void testRoundSizeIsOneConstant() {
    CHECK_EQ(kRoundSize, 17u);
}

void testRoundTakesLowestBoxesFirst() {
    const LevelChapter c = chapter("A1", "t", 6);
    const ProgressMap progress = {{"t_1", 3}, {"t_2", 0}, {"t_3", 1}, {"t_4", 0}, {"t_5", 6}, {"t_6", 1}};
    std::mt19937 random(1);
    const std::vector<std::size_t> round = roundPositions(c, progress, 4, random);
    CHECK_EQ(round.size(), 4u);
    std::vector<std::size_t> firstTwo(round.begin(), round.begin() + 2);
    std::sort(firstTwo.begin(), firstTwo.end());
    CHECK(firstTwo == std::vector<std::size_t>({1, 3}));   // the two words in box 0
    std::vector<std::size_t> nextTwo(round.begin() + 2, round.end());
    std::sort(nextTwo.begin(), nextTwo.end());
    CHECK(nextTwo == std::vector<std::size_t>({2, 5}));    // then the two words in box 1
}

void testRoundIsLimitedAndHandlesSmallChapters() {
    const LevelChapter c = chapter("A1", "t", 25);
    std::mt19937 random(2);
    CHECK_EQ(roundPositions(c, {}, kRoundSize, random).size(), kRoundSize);
    const LevelChapter small = chapter("A1", "s", 3);
    CHECK_EQ(roundPositions(small, {}, kRoundSize, random).size(), 3u);
    CHECK(roundPositions(small, {}, 0, random).empty());
}

void testRoundShufflesWithinABox() {
    const LevelChapter c = chapter("A1", "t", 20);
    std::mt19937 random(3);
    const std::vector<std::size_t> round = roundPositions(c, {}, 20, random);
    std::vector<std::size_t> sorted = round;
    std::sort(sorted.begin(), sorted.end());
    CHECK(sorted.front() == 0 && sorted.back() == 19);
    CHECK(std::adjacent_find(sorted.begin(), sorted.end()) == sorted.end());  // every word once
    CHECK(round != sorted);  // not in file order (20 words, fixed seed)
}

void testBoxPositionsAndCounts() {
    const LevelChapter c = chapter("A1", "t", 4);
    const ProgressMap progress = {{"t_1", 2}, {"t_3", 2}, {"t_4", 9}};
    std::mt19937 random(4);
    std::vector<std::size_t> box2 = boxPositions(c, progress, 2, random);
    std::sort(box2.begin(), box2.end());
    CHECK(box2 == std::vector<std::size_t>({0, 2}));
    CHECK(boxPositions(c, progress, 5, random).empty());
    CHECK(boxCounts(c, progress) == std::vector<std::size_t>({1, 0, 2, 0, 0, 0, 1}));  // 9 counts as 6
}

void testUnlockNews() {
    const LevelChain chain = {chapter("A1", "a", 1), chapter("A1", "b", 1), chapter("A2", "c", 1), chapter("A2", "d", 1)};
    const UnlockNews none = unlockNews(chain, 2, 2);
    CHECK(none.chapters.empty() && none.levels.empty());
    const UnlockNews withinA1 = unlockNews(chain, 1, 2);
    CHECK(withinA1.chapters == std::vector<std::size_t>({2}));
    CHECK(withinA1.levels.empty());
    const UnlockNews intoA2 = unlockNews(chain, 2, 4);
    CHECK(intoA2.chapters == std::vector<std::size_t>({3, 4}));
    CHECK(intoA2.levels == std::vector<std::string>({"A2"}));
    CHECK(unlockNews(chain, 3, 9).chapters == std::vector<std::size_t>({4}));  // limited to the chain
}

void testLevelsAndPositions() {
    const LevelChain chain = {chapter("A1", "a", 1), chapter("A1", "b", 1), chapter("A2", "c", 1)};
    CHECK(chainLevels(chain) == std::vector<std::string>({"A1", "A2"}));
    CHECK(levelPositions(chain, "A2") == std::vector<std::size_t>({3}));
    CHECK(levelPositions(chain, "B1").empty());
    CHECK(chainLevels({}).empty());
}

} // namespace

int main() {
    testRoundSizeIsOneConstant();
    testRoundTakesLowestBoxesFirst();
    testRoundIsLimitedAndHandlesSmallChapters();
    testRoundShufflesWithinABox();
    testBoxPositionsAndCounts();
    testUnlockNews();
    testLevelsAndPositions();
    return test_support::summary();
}
