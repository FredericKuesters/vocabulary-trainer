// Tests for the Level Mode chain and unlocking (src/Engine/LevelChain.*, src/Engine/LevelProgress.*)
#include "Engine/LevelProgress.h"
#include "test_support.h"

#include <cmath>

namespace {

bool near(double actual, double expected) {
    return std::fabs(actual - expected) < 1e-9;
}

// A chain of `count` chapters with `words` words each; the first `inA1` chapters are A1, the rest A2.
LevelChain makeChain(std::size_t count, std::size_t words = 2, std::size_t inA1 = 1000) {
    LevelChain chain;
    for (std::size_t c = 1; c <= count; ++c) {
        LevelChapter chapter{c <= inA1 ? "A1" : "A2", "topic" + std::to_string(c), {}, {}};
        for (std::size_t w = 1; w <= words; ++w) {
            const std::string id = chapter.topic + "_" + std::to_string(w);
            chapter.nativeTerms.push_back(Term{id, "de" + id, "", "", ""});
            chapter.targetTerms.push_back(Term{id, "es" + id, "", "", ""});
        }
        chain.push_back(chapter);
    }
    return chain;
}

void setChapter(ProgressMap& progress, const LevelChain& chain, std::size_t position, int box) {
    for (const std::string& id : chain.at(position - 1).ids()) progress[id] = box;
}

void testStartUnlocksOnlyChapterOne() {
    const LevelChain chain = makeChain(5);
    CHECK_EQ(unlockedChapterCount(chain, {}, 0), 1u);
    CHECK_EQ(unlockedChapterCount(chain, {}, 1), 1u);
    CHECK_EQ(unlockedChapterCount({}, {}, 3), 0u);  // empty chain
}

// The user's example: chapter 1 completely in box 6 -> chapters 1-7 unlocked,
// although chapters 2-6 were never learned.
void testChapterOneInBoxSixUnlocksSeven() {
    const LevelChain chain = makeChain(10);
    ProgressMap progress;
    setChapter(progress, chain, 1, 6);
    CHECK_EQ(unlockedChapterCount(chain, progress, 1), 7u);
}

void testAllCorrectOnceUnlocksNextChapter() {
    const LevelChain chain = makeChain(5);
    ProgressMap progress;
    setChapter(progress, chain, 1, 1);
    CHECK_EQ(unlockedChapterCount(chain, progress, 1), 2u);
}

void testOneWordStillNewBlocks() {
    const LevelChain chain = makeChain(5);
    ProgressMap progress;
    setChapter(progress, chain, 1, 6);
    progress[chain[0].ids()[1]] = 0;  // one word never answered correctly
    CHECK_EQ(lowestBox(chain[0], progress), 0);
    CHECK_EQ(unlockedChapterCount(chain, progress, 1), 1u);
}

void testUnlockedChaptersChainFurther() {
    const LevelChain chain = makeChain(10);
    ProgressMap progress;
    setChapter(progress, chain, 1, 1);  // -> 2
    setChapter(progress, chain, 2, 2);  // -> 4
    setChapter(progress, chain, 4, 3);  // -> 7 (chapter 3 still new)
    CHECK_EQ(unlockedChapterCount(chain, progress, 1), 7u);
}

void testFallingBackNeverLocksAgain() {
    const LevelChain chain = makeChain(10);
    ProgressMap progress;
    setChapter(progress, chain, 1, 6);
    const std::size_t stored = unlockedChapterCount(chain, progress, 1);
    setChapter(progress, chain, 1, 1);  // words fell back after wrong answers
    CHECK_EQ(unlockedChapterCount(chain, progress, stored), 7u);
    CHECK_EQ(unlockedChapterCount(chain, {}, stored), 7u);
}

void testLimitedToChainLength() {
    const LevelChain chain = makeChain(3);
    ProgressMap progress;
    setChapter(progress, chain, 1, 6);
    CHECK_EQ(unlockedChapterCount(chain, progress, 1), 3u);
    CHECK_EQ(unlockedChapterCount(chain, {}, 99), 3u);  // stored value larger than the chain
}

void testChainContinuesIntoNextLevel() {
    const LevelChain chain = makeChain(4, 2, 2);  // A1: 1-2, A2: 3-4
    ProgressMap progress;
    setChapter(progress, chain, 1, 1);
    setChapter(progress, chain, 2, 1);  // last A1 chapter
    const std::size_t unlocked = unlockedChapterCount(chain, progress, 1);
    CHECK_EQ(unlocked, 3u);
    CHECK(chapterRefAt(chain, unlocked) == (ChapterRef{"A2", "topic3"}));
}

void testChapterPositions() {
    const LevelChain chain = makeChain(4, 2, 2);
    CHECK(chapterPosition(chain, {"A2", "topic4"}) == std::optional<std::size_t>(4));
    CHECK(!chapterPosition(chain, {"A1", "topic4"}));  // topic exists, but in another level
    CHECK(!chapterPosition(chain, {"A1", "gone"}));
    CHECK(chapterRefAt(chain, 1) == (ChapterRef{"A1", "topic1"}));
}

void testPercentages() {
    const LevelChain chain = makeChain(3, 2, 2);  // A1: 1-2, A2: 3
    ProgressMap progress;
    setChapter(progress, chain, 1, 6);
    progress[chain[1].ids()[0]] = 3;
    CHECK(near(chapterPercent(chain[0], progress), 100.0));
    CHECK(near(chapterPercent(chain[1], progress), 25.0));          // (3 + 0) / 12
    CHECK(near(levelPercent(chain, "A1", progress), 62.5));         // (12 + 3) / 24
    CHECK(near(levelPercent(chain, "A2", progress), 0.0));
    CHECK(near(levelPercent(chain, "B1", progress), 0.0));          // no such level
    CHECK(near(languagePercent(chain, progress), 41.666666666666664));  // 15 / 36
}

// ---------- pairing master and translation ----------

Term term(const std::string& id, const std::string& word, const std::string& context = "") {
    return Term{id, word, "hint " + word, "example " + word, context};
}

void testPairChapters() {
    const std::vector<TopicTerms> native = {
        {"family", {term("family_0001", "die Mutter"), term("family_0002", "der Vater")}},
        {"animals", {term("animals_0001", "der Hund")}},
        {"food", {term("food_0001", "das Brot"), term("food_0002", "das Wasser")}},
    };
    const std::vector<TopicTerms> target = {
        {"food", {term("food_0002", "el agua")}},
        {"family", {term("family_0002", "el padre"), term("family_0001", "la madre")}},
        {"colors", {term("colors_0001", "rojo")}},  // not in the master: ignored
    };
    const std::vector<LevelChapter> chapters = pairChapters("A1", native, target);
    CHECK_EQ(chapters.size(), 2u);  // animals has no translation
    CHECK_EQ(chapters.at(0).topic, std::string("family"));
    CHECK(chapters.at(0).ids() == std::vector<std::string>({"family_0001", "family_0002"}));  // master order
    CHECK_EQ(chapters.at(0).targetTerms.at(0).word, std::string("la madre"));
    CHECK(chapters.at(1).ids() == std::vector<std::string>({"food_0002"}));  // untranslated food_0001 skipped
    CHECK_EQ(chapters.at(1).level, std::string("A1"));
}

void testChapterItemsBothDirections() {
    LevelChapter chapter{"A1", "verbs", {term("verbs_0001", "ser")}, {term("verbs_0001", "sein", "dauerhaft")}};
    const std::vector<StudyItem> deEs = chapterItems(chapter, Direction::NativeToTarget, "es", "de");
    CHECK_EQ(deEs.at(0).question, std::string("sein"));
    CHECK_EQ(deEs.at(0).questionContext, std::string("dauerhaft"));
    CHECK_EQ(deEs.at(0).answer, std::string("ser"));
    CHECK_EQ(deEs.at(0).answerLanguage, std::string("es"));
    const std::vector<StudyItem> esDe = chapterItems(chapter, Direction::TargetToNative, "es", "de");
    CHECK_EQ(esDe.at(0).question, std::string("ser"));
    CHECK(esDe.at(0).questionContext.empty());
}

} // namespace

int main() {
    testStartUnlocksOnlyChapterOne();
    testChapterOneInBoxSixUnlocksSeven();
    testAllCorrectOnceUnlocksNextChapter();
    testOneWordStillNewBlocks();
    testUnlockedChaptersChainFurther();
    testFallingBackNeverLocksAgain();
    testLimitedToChainLength();
    testChainContinuesIntoNextLevel();
    testChapterPositions();
    testPercentages();
    testPairChapters();
    testChapterItemsBothDirections();
    return test_support::summary();
}
