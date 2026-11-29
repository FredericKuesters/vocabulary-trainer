// End-to-end tests for Level Mode: whole sessions through runApp on the two-level chain fixture.
#include "Presentation/App.h"
#include "Presentation/LevelMenu.h"
#include "Storage/ProgressFile.h"
#include "Storage/UnlockFile.h"
#include "test_support.h"

#include <fstream>
#include <map>
#include <sstream>

namespace {

const std::filesystem::path kChainData = std::filesystem::path(VT_FIXTURE_DIR) / "chain" / "data";

// Main menu: 1 Level Mode, 3 Switch direction, 5 Quit.
// Level Mode: 1 = A1, 2 = A2; chapter list: number; chapter menu: 1 round, 2 box, 0 back.
const std::string kBackToMainAndQuit = "0\n0\n0\n5\n";

void installChainData(const std::filesystem::path& root) {
    std::filesystem::copy(kChainData, root / "data", std::filesystem::copy_options::recursive);
}

std::string runSession(const std::filesystem::path& root, const std::string& input) {
    SessionStart start = startSession(root);
    if (!start.ok) return "SESSION START FAILED";
    std::istringstream in(input);
    std::ostringstream out;
    runApp(start.session, in, out);
    return out.str();
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

std::map<std::string, std::string> snapshot(const std::filesystem::path& folder) {
    std::map<std::string, std::string> files;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(folder)) {
        if (!entry.is_regular_file()) continue;
        std::ifstream file(entry.path(), std::ios::binary);
        std::stringstream content;
        content << file.rdbuf();
        files[std::filesystem::relative(entry.path(), folder).string()] = content.str();
    }
    return files;
}

ProgressMap progressOf(const std::filesystem::path& root, const std::string& key) {
    return loadProgressFile(progressFilePath(root, key)).progress;
}

std::optional<ChapterRef> unlockOf(const std::filesystem::path& root, const std::string& key) {
    return loadUnlockFile(unlockFilePath(root, key)).chapter;
}

// family_0001 is new (box 0), family_0002 in box 1: a round asks die Mutter first.
void seedFamily(const std::filesystem::path& root) {
    saveProgressFile(progressFilePath(root, "es_de"), {{"family_0002", 1}});
}

void testTopicDisplayName() {
    CHECK_EQ(topicDisplayName("basic_verbs"), std::string("Basic verbs"));
    CHECK_EQ(topicDisplayName("food"), std::string("Food"));
    CHECK_EQ(topicDisplayName(""), std::string(""));
}

void testOverviewLockedLevelAndChapter() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string out = runSession(root.path(), "1\n2\n1\n2\n0\n0\n5\n");
    CHECK(contains(out, "Level Mode: 0 % (A1 0 %)   |   My Words: 0 words, 0 %"));
    CHECK(contains(out, "1. Level Mode\n2. My Words\n3. Switch direction\n4. Switch language\n5. Quit"));
    CHECK(contains(out, "Word lists are read-only. Your own words: My Words."));
    CHECK(contains(out, "1. A1   2 chapters   0 %   (unlocked: 1 of 2)"));
    CHECK(contains(out, "2. A2   [locked]"));
    CHECK(contains(out, "[Info] Level A2 is locked."));
    CHECK(contains(out, "Food                [locked]"));
    CHECK(contains(out, "[Info] Chapter 02 is locked."));
}

void testRoundUnlocksNextChapter() {
    test_support::TempDir root;
    installChainData(root.path());
    seedFamily(root.path());
    const std::string out = runSession(root.path(), "1\n1\n1\n1\nMutter\nVater\n" + kBackToMainAndQuit);
    CHECK(contains(out, "1. Learn a round (17 words, lowest boxes first)\n2. Learn one box (0-6)\n0. Back"));
    CHECK(contains(out, "Word: la madre"));
    CHECK(contains(out, "You knew 2 of 2 words."));
    CHECK(contains(out, "Chapter 01 Family: 8 % -> 25 %"));
    CHECK(contains(out, "*** Chapter 02 Food (A1) unlocked! ***"));
    CHECK(!contains(out, "Level A2 unlocked"));
    const ProgressMap progress = progressOf(root.path(), "es_de");
    CHECK_EQ(boxOf(progress, "family_0001"), 1);
    CHECK_EQ(boxOf(progress, "family_0002"), 2);
    CHECK(unlockOf(root.path(), "es_de") == std::optional<ChapterRef>(ChapterRef{"A1", "food"}));
}

void testLastA1ChapterUnlocksA2() {
    test_support::TempDir root;
    installChainData(root.path());
    seedFamily(root.path());
    runSession(root.path(), "1\n1\n1\n1\nMutter\nVater\n" + kBackToMainAndQuit);
    const std::string out = runSession(root.path(), "1\n1\n2\n1\nBrot\n" + kBackToMainAndQuit);
    CHECK(contains(out, "*** Chapter 01 Family (A2) unlocked! ***"));
    CHECK(contains(out, "*** Level A2 unlocked! ***"));
    CHECK(unlockOf(root.path(), "es_de") == std::optional<ChapterRef>(ChapterRef{"A2", "family"}));
    const std::string later = runSession(root.path(), "1\n0\n5\n");
    CHECK(contains(later, "2. A2   2 chapters   0 %   (unlocked: 1 of 2)"));
}

void testDataFolderIsNeverWritten() {
    test_support::TempDir root;
    installChainData(root.path());
    seedFamily(root.path());
    const auto before = snapshot(root.path() / "data");
    runSession(root.path(), "1\n1\n1\n1\nMutter\nVater\n2\n1\nVater\n" + kBackToMainAndQuit);
    CHECK(snapshot(root.path() / "data") == before);
    CHECK(std::filesystem::exists(progressFilePath(root.path(), "es_de")));
}

void testLearnOneBox() {
    test_support::TempDir root;
    installChainData(root.path());
    seedFamily(root.path());
    const std::string out = runSession(root.path(), "1\n1\n1\n2\n1\nVater\n2\n5\n" + kBackToMainAndQuit);
    CHECK(contains(out, "Words per box:  0: 1  1: 1"));
    CHECK(contains(out, "You knew 1 of 1 words."));   // only the word in box 1
    CHECK(contains(out, "[Info] There are no words to learn here."));  // box 5 is empty
    CHECK_EQ(boxOf(progressOf(root.path(), "es_de"), "family_0001"), 0);
}

void testDirectionsKeepTheirOwnProgress() {
    test_support::TempDir root;
    installChainData(root.path());
    seedFamily(root.path());
    runSession(root.path(), "1\n1\n1\n1\nMutter\nVater\n" + kBackToMainAndQuit);
    // DE -> ES has its own progress; seed it so the order of the round is fixed (lowest box first).
    saveProgressFile(progressFilePath(root.path(), "de_es"), {{"family_0002", 1}});
    const std::string out = runSession(root.path(), "3\n1\n1\n1\n1\nla madre\nel padre\n" + kBackToMainAndQuit);
    CHECK(contains(out, "--- Level Mode (Spanish, DE -> ES) ---"));
    CHECK(contains(out, "Your answer (Spanish)"));
    CHECK(contains(out, "You knew 2 of 2 words."));
    CHECK(contains(out, "*** Chapter 02 Food (A1) unlocked! ***"));  // lowest box now 1 -> chapter 1 + 1
    CHECK(unlockOf(root.path(), "de_es") == std::optional<ChapterRef>(ChapterRef{"A1", "food"}));
    CHECK_EQ(boxOf(progressOf(root.path(), "de_es"), "family_0001"), 1);
    CHECK_EQ(boxOf(progressOf(root.path(), "es_de"), "family_0001"), 1);  // ES -> DE unchanged
}

void testEndOfInputCancelsTheRound() {
    test_support::TempDir root;
    installChainData(root.path());
    seedFamily(root.path());
    const std::string out = runSession(root.path(), "1\n1\n1\n1\nMutter\n");
    CHECK(contains(out, "[Info] Round cancelled (input ended). The current word was not graded."));
    CHECK(contains(out, "You knew 1 of 1 words."));
    CHECK_EQ(boxOf(progressOf(root.path(), "es_de"), "family_0002"), 1);  // not graded
    CHECK(contains(out, "[Info] Goodbye!"));
}

void testInvalidUnlockFileBlocksLevelMode() {
    test_support::TempDir root;
    installChainData(root.path());
    const auto path = unlockFilePath(root.path(), "es_de");
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path) << "broken\n";
    const std::string out = runSession(root.path(), "1\n5\n");
    CHECK(contains(out, "Level Mode: file error"));
    CHECK(contains(out, "Level Mode cannot be opened because a file is invalid"));
    std::ifstream file(path);
    std::string line;
    std::getline(file, line);
    CHECK_EQ(line, std::string("broken"));
}

void testNoWordListsForLanguage() {
    test_support::TempDir root;
    std::filesystem::create_directories(root.path() / "data" / "de");
    std::filesystem::create_directories(root.path() / "data" / "es");
    std::filesystem::copy_file(kChainData / "de" / "language.tsv", root.path() / "data" / "de" / "language.tsv");
    std::filesystem::copy_file(kChainData / "es" / "language.tsv", root.path() / "data" / "es" / "language.tsv");
    const std::string out = runSession(root.path(), "1\n5\n");
    CHECK(contains(out, "Level Mode: no word lists yet"));
    CHECK(contains(out, "[Info] There are no word lists for Spanish yet."));
}

} // namespace

int main() {
    testTopicDisplayName();
    testOverviewLockedLevelAndChapter();
    testRoundUnlocksNextChapter();
    testLastA1ChapterUnlocksA2();
    testDataFolderIsNeverWritten();
    testLearnOneBox();
    testDirectionsKeepTheirOwnProgress();
    testEndOfInputCancelsTheRound();
    testInvalidUnlockFileBlocksLevelMode();
    testNoWordListsForLanguage();
    return test_support::summary();
}
