// Tests for the Level Mode files: chain loading from data/ (two levels) and progress/*_unlock.tsv.
#include "Engine/LevelProgress.h"
#include "Storage/LevelChainLoader.h"
#include "Storage/ProgressFile.h"
#include "Storage/LevelStore.h"
#include "Storage/UnlockFile.h"
#include "test_support.h"

#include <fstream>

namespace {

const std::filesystem::path kChainData = std::filesystem::path(VT_FIXTURE_DIR) / "chain" / "data";

void writeRaw(const std::filesystem::path& path, const std::string& content) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << content;
}

void testChainOverTwoLevels() {
    const LevelChainLoad load = loadLevelChain(kChainData, "es", "de");
    CHECK(load.errors.empty());
    CHECK_EQ(load.chain.size(), 4u);  // A1 animals has no translation
    CHECK(chapterRefAt(load.chain, 1) == (ChapterRef{"A1", "family"}));
    CHECK(chapterRefAt(load.chain, 2) == (ChapterRef{"A1", "food"}));
    CHECK(chapterRefAt(load.chain, 3) == (ChapterRef{"A2", "family"}));  // same topic, next level
    CHECK(chapterRefAt(load.chain, 4) == (ChapterRef{"A2", "colors"}));
    CHECK(load.chain.at(1).ids() == std::vector<std::string>({"food_0001"}));  // food_0002 untranslated
    CHECK(load.chain.at(2).ids() == std::vector<std::string>({"family_0003", "family_0004"}));
}

void testUnlockCrossesFromA1IntoA2() {
    const LevelChain chain = loadLevelChain(kChainData, "es", "de").chain;
    ProgressMap progress = {{"family_0001", 1}, {"family_0002", 1}, {"food_0001", 1}};
    const std::size_t unlocked = unlockedChapterCount(chain, progress, 1);
    CHECK_EQ(unlocked, 3u);
    CHECK(chapterRefAt(chain, unlocked) == (ChapterRef{"A2", "family"}));
    progress["food_0001"] = 2;  // last A1 chapter reaches two chapters further
    CHECK_EQ(unlockedChapterCount(chain, progress, unlocked), 4u);
}

void testUnlockFileRoundTrip() {
    test_support::TempDir root;
    const auto path = unlockFilePath(root.path(), "es_de");
    CHECK(path == root.path() / "progress" / "es_de_unlock.tsv");
    const UnlockLoadResult missing = loadUnlockFile(path);
    CHECK(missing.ok);
    CHECK(!missing.chapter);

    CHECK(saveUnlockFile(path, {"A2", "family"}));
    const UnlockLoadResult loaded = loadUnlockFile(path);
    CHECK(loaded.ok);
    CHECK(loaded.chapter == std::optional<ChapterRef>(ChapterRef{"A2", "family"}));

    std::ifstream file(path);
    std::string header;
    std::getline(file, header);
    CHECK_EQ(header, std::string("key\tvalue"));
}

void testInvalidUnlockFiles() {
    const std::vector<std::string> bodies = {
        "key\tvalue\nlevel\tA1\n",                              // topic missing
        "key\tvalue\nlevel\tA1\nlevel\tA2\ntopic\tfamily\n",     // key twice
        "key\tvalue\nlevel\tZ9\ntopic\tfamily\n",               // not a CEFR level
        "key\tvalue\nlevel\tA1\ntopic\tFamily\n",               // upper case topic
        "key\tvalue\nlevel\tA1\ntopic\tfamily\nchapter\t3\n",    // unknown key
        "level\ttopic\nA1\tfamily\n",                           // wrong header
    };
    for (const std::string& body : bodies) {
        test_support::TempDir root;
        const auto path = unlockFilePath(root.path(), "es_de");
        writeRaw(path, body);
        const UnlockLoadResult result = loadUnlockFile(path);
        CHECK(!result.ok);
        CHECK(!result.error.empty());
    }
}

void testStoredChapterThatNoLongerExists() {
    const LevelChain chain = loadLevelChain(kChainData, "es", "de").chain;
    CHECK(!chapterPosition(chain, {"A1", "animals"}));  // untranslated chapters are not in the chain
    CHECK(!chapterPosition(chain, {"A1", "removed"}));
}

// Both directions: own progress file, own unlock file, own percentages.
void testDirectionsAreSeparate() {
    test_support::TempDir root;
    const LevelChain chain = loadLevelChain(kChainData, "es", "de").chain;
    const ProgressMap esDe = {{"family_0001", 6}, {"family_0002", 6}};
    const ProgressMap deEs = {{"family_0001", 1}};
    CHECK(saveProgressFile(progressFilePath(root.path(), "es_de"), esDe));
    CHECK(saveProgressFile(progressFilePath(root.path(), "de_es"), deEs));

    const ProgressMap loadedEsDe = loadProgressFile(progressFilePath(root.path(), "es_de")).progress;
    const ProgressMap loadedDeEs = loadProgressFile(progressFilePath(root.path(), "de_es")).progress;
    const std::size_t unlockedEsDe = unlockedChapterCount(chain, loadedEsDe, 1);
    const std::size_t unlockedDeEs = unlockedChapterCount(chain, loadedDeEs, 1);
    CHECK_EQ(unlockedEsDe, 4u);  // 1 + 6, limited to the chain
    CHECK_EQ(unlockedDeEs, 1u);  // family_0002 still new

    CHECK(saveUnlockFile(unlockFilePath(root.path(), "es_de"), chapterRefAt(chain, unlockedEsDe)));
    CHECK(saveUnlockFile(unlockFilePath(root.path(), "de_es"), chapterRefAt(chain, unlockedDeEs)));
    CHECK(loadUnlockFile(unlockFilePath(root.path(), "es_de")).chapter == std::optional<ChapterRef>(ChapterRef{"A2", "colors"}));
    CHECK(loadUnlockFile(unlockFilePath(root.path(), "de_es")).chapter == std::optional<ChapterRef>(ChapterRef{"A1", "family"}));

    CHECK(chapterPercent(chain[0], loadedEsDe) > chapterPercent(chain[0], loadedDeEs));
    CHECK(levelPercent(chain, "A1", loadedEsDe) != levelPercent(chain, "A1", loadedDeEs));
}

// A project folder whose data/ is the two-level chain fixture.
void installChainData(const std::filesystem::path& root) {
    std::filesystem::copy(kChainData, root / "data", std::filesystem::copy_options::recursive);
}

void testLevelStoreStartsWithChapterOne() {
    test_support::TempDir root;
    installChainData(root.path());
    const LevelLoad load = loadLevelData(root.path(), "es", "de", Direction::TargetToNative);
    CHECK(load.ok);
    CHECK(load.warnings.empty());
    CHECK_EQ(load.data.chain.size(), 4u);
    CHECK_EQ(load.data.unlocked, 1u);
    CHECK(loadUnlockFile(unlockFilePath(root.path(), "es_de")).chapter ==
          std::optional<ChapterRef>(ChapterRef{"A1", "family"}));  // stored right away
}

void testLevelStoreRecomputesAndNeverDecreases() {
    test_support::TempDir root;
    installChainData(root.path());
    saveProgressFile(progressFilePath(root.path(), "es_de"), {{"family_0001", 6}, {"family_0002", 6}});
    LevelLoad load = loadLevelData(root.path(), "es", "de", Direction::TargetToNative);
    CHECK_EQ(load.data.unlocked, 4u);

    load.data.progress = {};  // all boxes dropped
    CHECK(saveLevelProgress(root.path(), load.data));
    const LevelLoad again = loadLevelData(root.path(), "es", "de", Direction::TargetToNative);
    CHECK_EQ(again.data.unlocked, 4u);  // still unlocked
}

void testLevelStoreUnknownStoredChapter() {
    test_support::TempDir root;
    installChainData(root.path());
    saveUnlockFile(unlockFilePath(root.path(), "de_es"), {"A1", "removed"});
    const LevelLoad load = loadLevelData(root.path(), "es", "de", Direction::NativeToTarget);
    CHECK(load.ok);
    CHECK_EQ(load.warnings.size(), 1u);
    CHECK(load.warnings.at(0).find("A1 removed no longer exists") != std::string::npos);
    CHECK_EQ(load.data.unlocked, 1u);
}

void testLevelStoreInvalidFilesAreNotTouched() {
    test_support::TempDir root;
    installChainData(root.path());
    const auto unlock = unlockFilePath(root.path(), "es_de");
    writeRaw(unlock, "broken\n");
    const LevelLoad load = loadLevelData(root.path(), "es", "de", Direction::TargetToNative);
    CHECK(!load.ok);
    CHECK_EQ(load.errors.size(), 1u);
    std::ifstream file(unlock);
    std::string content;
    std::getline(file, content);
    CHECK_EQ(content, std::string("broken"));
}

} // namespace

int main() {
    testLevelStoreStartsWithChapterOne();
    testLevelStoreRecomputesAndNeverDecreases();
    testLevelStoreUnknownStoredChapter();
    testLevelStoreInvalidFilesAreNotTouched();
    testChainOverTwoLevels();
    testUnlockCrossesFromA1IntoA2();
    testUnlockFileRoundTrip();
    testInvalidUnlockFiles();
    testStoredChapterThatNoLongerExists();
    testDirectionsAreSeparate();
    return test_support::summary();
}
