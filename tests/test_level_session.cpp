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

// Main menu: 1 Level Mode, 3 Switch direction, q quits.
// Level Mode: 1 = A1, 2 = A2; chapter list: number; chapter menu: 1 round, 2 box, 0 back.
const std::string kBackToMainAndQuit = "0\n0\n0\nq\n";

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
    const std::string out = runSession(root.path(), "1\n2\n1\n2\n0\n0\nq\n");
    CHECK(contains(out, "Level Mode: 0 % (A1 0 %)   |   My Words: 0 words, 0 %"));
    CHECK(contains(out, "1. Level Mode\n2. My Words\n3. Switch direction\n4. Switch language\n[q] Quit"));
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
    CHECK(contains(out, "1. Learn a round (17 words, lowest boxes first)\n2. Learn one box (0-6)\n"
                        "3. Gap text round (17 sentences, choose or type the missing word)\n"
                        "4. Grammar (no packs yet)\n0. Back"));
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
    const std::string later = runSession(root.path(), "1\n0\nq\n");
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
    const std::string out = runSession(root.path(), "1\nq\n");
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
    const std::string out = runSession(root.path(), "1\nq\n");
    CHECK(contains(out, "Level Mode: no word lists yet"));
    CHECK(contains(out, "[Info] There are no word lists for Spanish yet."));
}

// ---------- menu jumps (q, m, l, c) ----------

const std::string kBar = "[q] Quit  [m] Main menu  [l] Level  [c] Chapter";

std::size_t countOf(const std::string& text, const std::string& part) {
    std::size_t count = 0;
    for (std::size_t pos = text.find(part); pos != std::string::npos; pos = text.find(part, pos + 1)) ++count;
    return count;
}

// ES -> DE: chapters 1-3 (A1 family, A1 food, A2 family) are unlocked.
void unlockUpToA2(const std::filesystem::path& root) {
    saveUnlockFile(unlockFilePath(root, "es_de"), ChapterRef{"A2", "family"});
}

void testJumpBarIsShownInEveryMenu() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string out = runSession(root.path(), "1\n1\n1\n0\n0\n0\nq\n");
    CHECK(contains(out, "4. Switch language\n" + kBar + "\nYour choice: "));                    // main menu
    CHECK(contains(out, "0. Back\n" + kBar + "\nYour choice: "));                    // level list
    CHECK(contains(out, "\n" + kBar + "\nChoose a chapter (0 = back): "));           // chapter list
    CHECK(contains(out, "4. Grammar (no packs yet)\n0. Back\n" + kBar +
                        "\nYour choice: "));  // chapter menu
    CHECK_EQ(countOf(out, kBar), 7u);
}

void testMainMenuHasNoQuitNumber() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string out = runSession(root.path(), "5\nq\n");
    CHECK(!contains(out, "5. Quit"));
    CHECK(contains(out, "[Error] Invalid choice! Please try again."));
    CHECK_EQ(countOf(out, "--- Main menu ---"), 2u);  // 5 does not quit, the menu is shown again
    CHECK(contains(out, "[Info] Goodbye!"));
}

void testQuitFromChapterMenu() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string out = runSession(root.path(), "1\n1\n1\nQ\n");
    CHECK_EQ(countOf(out, "--- Main menu ---"), 1u);
    CHECK(contains(out, "--- A1 - 01 Family"));
    CHECK(contains(out, "[Info] Goodbye!"));
}

void testMainMenuFromChapterMenu() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string out = runSession(root.path(), "1\n1\n1\nm\nq\n");
    CHECK_EQ(countOf(out, "--- Main menu ---"), 2u);
    CHECK_EQ(countOf(out, "--- Level Mode ("), 1u);  // the level list was skipped
    CHECK(contains(out, "[Info] Goodbye!"));
}

void testLevelFromChapterMenuShowsItsChapterList() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string out = runSession(root.path(), "1\n1\n1\nl\n0\n0\nq\n");
    CHECK_EQ(countOf(out, "--- A1 (Spanish, ES -> DE)"), 2u);
    CHECK_EQ(countOf(out, "--- Level Mode ("), 2u);  // 0 in the chapter list goes back to the level list
}

void testChapterJumpWithoutTargetOpensHighestUnlocked() {
    test_support::TempDir root;
    installChainData(root.path());
    unlockUpToA2(root.path());
    const std::string out = runSession(root.path(), "c\n0\n0\n0\nq\n");
    CHECK(contains(out, "--- A2 - 01 Family"));
    CHECK(contains(out, "--- A2 (Spanish, ES -> DE)"));  // 0 goes back to the chapter list of A2
    CHECK_EQ(countOf(out, "--- Main menu ---"), 2u);
}

void testLevelJumpWithoutTargetOpensHighestUnlockedLevel() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string fresh = runSession(root.path(), "l\nq\n");
    CHECK(contains(fresh, "--- A1 (Spanish, ES -> DE)"));
    unlockUpToA2(root.path());
    const std::string out = runSession(root.path(), "l\nq\n");
    CHECK(contains(out, "--- A2 (Spanish, ES -> DE)"));
    CHECK(!contains(out, "--- A1 (Spanish, ES -> DE)"));
}

void testJumpsUseTheRememberedChapterAndLevel() {
    test_support::TempDir root;
    installChainData(root.path());
    unlockUpToA2(root.path());
    // Open A1 Family, go to the main menu, jump back with c; then to the main menu and l.
    const std::string out = runSession(root.path(), "1\n1\n1\nm\nc\nm\nl\nq\n");
    CHECK_EQ(countOf(out, "--- A1 - 01 Family"), 2u);
    CHECK(!contains(out, "--- A2 - 01 Family"));
    CHECK(contains(out, "--- A1 (Spanish, ES -> DE)"));
    CHECK(!contains(out, "--- A2 (Spanish, ES -> DE)"));
}

void testRememberedChapterLockedInOtherDirection() {
    test_support::TempDir root;
    installChainData(root.path());
    unlockUpToA2(root.path());
    // A2 Family in ES -> DE, then DE -> ES (only chapter 1 unlocked): c opens A1 Family.
    const std::string out = runSession(root.path(), "1\n2\n1\nm\n3\nc\nq\n");
    CHECK(contains(out, "--- A2 - 01 Family (ES -> DE)"));
    CHECK(contains(out, "--- A1 - 01 Family (DE -> ES)"));
}

void testProgressIsSavedBeforeAJump() {
    test_support::TempDir root;
    installChainData(root.path());
    seedFamily(root.path());
    runSession(root.path(), "1\n1\n1\n1\nMutter\nVater\nq\n");
    const ProgressMap progress = progressOf(root.path(), "es_de");
    CHECK_EQ(boxOf(progress, "family_0001"), 1);
    CHECK_EQ(boxOf(progress, "family_0002"), 2);
    CHECK(unlockOf(root.path(), "es_de") == std::optional<ChapterRef>(ChapterRef{"A1", "food"}));
}

void testInvalidShortcutIsRejected() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string out = runSession(root.path(), "x\nqq\n/q\nq\n");
    CHECK_EQ(countOf(out, "[Error] Invalid input! Please enter a number or q, m, l, c: "), 3u);
    CHECK(contains(out, "[Info] Goodbye!"));
}

void testJumpWithoutWordListsReturnsToMainMenu() {
    test_support::TempDir root;
    std::filesystem::create_directories(root.path() / "data" / "de");
    std::filesystem::create_directories(root.path() / "data" / "es");
    std::filesystem::copy_file(kChainData / "de" / "language.tsv", root.path() / "data" / "de" / "language.tsv");
    std::filesystem::copy_file(kChainData / "es" / "language.tsv", root.path() / "data" / "es" / "language.tsv");
    const std::string out = runSession(root.path(), "c\nl\nq\n");
    CHECK_EQ(countOf(out, "[Info] There are no word lists for Spanish yet."), 2u);
    CHECK_EQ(countOf(out, "--- Main menu ---"), 3u);
}

void testBoxPromptJumpsInLevelMode() {
    test_support::TempDir root;
    installChainData(root.path());
    // box prompt: c stays in the chapter, l goes to the chapter list, 9 is rejected
    const std::string out = runSession(root.path(), "1\n1\n1\n2\nc\n2\n9\n2\nl\nq\n");
    CHECK_EQ(countOf(out, "--- A1 - 01 Family"), 3u);
    CHECK(contains(out, "[Error] Please choose a box from 0 to 6."));
    CHECK_EQ(countOf(out, "--- A1 (Spanish, ES -> DE)"), 2u);
    CHECK(!contains(out, "Word: "));
}

void testChapterJumpFromMyWords() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string out = runSession(root.path(), "2\nc\nq\n");
    CHECK(contains(out, "--- My Words ("));
    CHECK(contains(out, "--- A1 - 01 Family"));
}

void testQuizJumpSavesTheRoundFirst() {
    test_support::TempDir root;
    installChainData(root.path());
    seedFamily(root.path());
    // round asks die Mutter (box 0) first, then der Vater (box 1): answer one, then /m
    const std::string out = runSession(root.path(), "1\n1\n1\n1\nMutter\n/m\nq\n");
    CHECK(contains(out, "[Info] Round stopped. The current word was not graded."));
    CHECK(contains(out, "You knew 1 of 1 words."));
    CHECK_EQ(countOf(out, "--- Main menu ---"), 2u);
    const ProgressMap progress = progressOf(root.path(), "es_de");
    CHECK_EQ(boxOf(progress, "family_0001"), 1);
    CHECK_EQ(boxOf(progress, "family_0002"), 1);  // not graded
    CHECK(unlockOf(root.path(), "es_de") == std::optional<ChapterRef>(ChapterRef{"A1", "food"}));
    CHECK(contains(out, "*** Chapter 02 Food (A1) unlocked! ***"));  // shown before the jump
}

void testQuizJumpToChapterAndLevel() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string toChapter = runSession(root.path(), "1\n1\n1\n1\n/c\nq\n");
    CHECK_EQ(countOf(toChapter, "--- A1 - 01 Family"), 2u);   // back in the chapter menu
    const std::string toLevel = runSession(root.path(), "1\n1\n1\n1\n/L\nq\n");
    CHECK_EQ(countOf(toLevel, "--- A1 (Spanish, ES -> DE)"), 2u);
    const std::string quit = runSession(root.path(), "1\n1\n1\n1\n/q\n");
    CHECK_EQ(countOf(quit, "--- Main menu ---"), 1u);
    CHECK(contains(quit, "[Info] Goodbye!"));
    CHECK(!std::filesystem::exists(progressFilePath(root.path(), "es_de")));  // nothing answered
}

// ---------- gap texts ----------

std::string readFile(const std::filesystem::path& path) {
    std::ifstream file(path);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

void testGapRoundWithChoicesSavesOnlyGapProgress() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string out = runSession(root.path(), "1\n1\n1\n3\n1\n1\n0\n0\n0\nq\n");
    CHECK(contains(out, "Gap texts: 0 %"));
    CHECK(contains(out, "Sentence: Mi ___ cocina.") || contains(out, "Sentence: Mi ___ lee."));
    CHECK(contains(out, "Word: die Mutter") || contains(out, "Word: der Vater"));
    CHECK(contains(out, "Your choice (1-2) [? for a hint]: "));
    CHECK(contains(out, "--- Gap text round finished ---"));
    CHECK(contains(out, "of 2 gaps"));
    const std::string saved = readFile(root.path() / "progress" / "es_gap.tsv");
    CHECK(contains(saved, "family_0001\t"));
    CHECK(contains(saved, "family_0002\t"));
    CHECK(!std::filesystem::exists(progressFilePath(root.path(), "es_de")));  // word progress untouched
}

void testGapRoundTypingFromBoxTwo() {
    test_support::TempDir root;
    installChainData(root.path());
    std::filesystem::create_directories(root.path() / "progress");
    std::ofstream(root.path() / "progress" / "es_gap.tsv") << "id\tbox\nfamily_0001\t2\nfamily_0002\t3\n";
    // madre (box 2) comes first, then padre (box 3); "?" shows the hint.
    const std::string out = runSession(root.path(), "1\n1\n1\n3\n?\nmadre\npadre\n0\n0\n0\nq\n");
    CHECK(contains(out, "Your answer (Spanish) [? for a hint]: "));
    CHECK(contains(out, "[Hint] feminin"));
    CHECK(contains(out, "Sentence: Mi madre cocina."));
    CHECK(contains(out, "You knew 2 of 2 gaps."));
    CHECK(contains(out, "Gap texts 01 Family: 42 % -> 58 %"));
    const std::string saved = readFile(root.path() / "progress" / "es_gap.tsv");
    CHECK(contains(saved, "family_0001\t3"));
    CHECK(contains(saved, "family_0002\t4"));
}

void testGapRoundJumpSavesNothingUnanswered() {
    test_support::TempDir root;
    installChainData(root.path());
    const std::string out = runSession(root.path(), "1\n1\n1\n3\n9\n/m\nq\n");
    CHECK(contains(out, "[Error] Please type a number from 1 to 2."));
    CHECK(contains(out, "[Info] Round stopped. The current sentence was not graded."));
    CHECK_EQ(countOf(out, "--- Main menu ---"), 2u);
    CHECK(!std::filesystem::exists(root.path() / "progress" / "es_gap.tsv"));
}

void testInvalidGapProgressBlocksLevelMode() {
    test_support::TempDir root;
    installChainData(root.path());
    std::filesystem::create_directories(root.path() / "progress");
    std::ofstream(root.path() / "progress" / "es_gap.tsv") << "broken\n";
    const std::string out = runSession(root.path(), "1\nq\n");
    CHECK(contains(out, "Level Mode cannot be opened because a file is invalid"));
    CHECK_EQ(readFile(root.path() / "progress" / "es_gap.tsv"), std::string("broken\n"));
}

// ---------- grammar packs ----------

// Pack "Artikel" with the words of A1 01 family (so it appears there): recognize, complete and
// apply (one each, so the order is known), no table of forms (its choices are random).
void installGrammarPack(const std::filesystem::path& root) {
    const auto dir = root / "data" / "es" / "A1" / "grammar" / "01_articles";
    std::filesystem::create_directories(dir);
    std::ofstream(dir / "pack.tsv") << "key\tvalue\ntitle\tArtikel\nrule\tla vor femininen Nomen.\n"
                                       "mistake\tel madre\ncorrection\tla madre\n";
    std::ofstream(dir / "exercises.tsv")
        << "id\tstage\tprompt\tcue\tchoices\tanswer\ttranslation\texplanation\twords\n"
           "articles_0001\texample\t{La} madre cocina.\t\t\t\tDie Mutter kocht.\t\tfamily_0001\n"
           "articles_0002\tapply\tMein Vater liest.\t\t\tMi padre lee.\t\tmi + Nomen\tfamily_0002\n"
           "articles_0003\tcomplete\tMi {madre} cocina.\tMutter\t\t\tMeine Mutter kocht.\tla madre\tfamily_0001\n"
           "articles_0004\trecognize\t{La} madre lee.\t\tEl | La\t\tDie Mutter liest.\tfeminin → la\tfamily_0001\n";
}

void testLockedGrammarPack() {
    test_support::TempDir root;
    installChainData(root.path());
    installGrammarPack(root.path());
    const std::string out = runSession(root.path(), "1\n1\n1\n4\n1\n0\n0\n0\n0\nq\n");
    CHECK(contains(out, "4. Grammar (1 pack)\n"));
    CHECK(contains(out, "--- Grammar: A1 - 01 Family ---\n1. Artikel   [locked: 0 of 2 words learned, 2 needed]\n0. Back\n" + kBar));
    CHECK(contains(out, "[Info] This pack is locked: 0 of 2 words learned, 2 needed."));
    CHECK(!std::filesystem::exists(root.path() / "progress" / "es_grammar.tsv"));
}

void testGrammarPackReadAndPractise() {
    test_support::TempDir root;
    installChainData(root.path());
    installGrammarPack(root.path());
    std::filesystem::create_directories(root.path() / "progress");
    // Unlocked by the other direction (DE -> ES): both words are in box 1 or higher there.
    std::ofstream(root.path() / "progress" / "de_es.tsv") << "id\tbox\nfamily_0001\t1\nfamily_0002\t2\n";
    const std::string input = "1\n1\n1\n4\n1\n2\n?\n2\nmadre\nmi padre es\n0\n0\n0\n0\n0\nq\n";
    const std::string out = runSession(root.path(), input);
    CHECK(contains(out, "1. Artikel   NEW\n"));
    CHECK(contains(out, "=== Artikel ===\nla vor femininen Nomen.\n\nExamples:\n  La madre cocina.  -  Die Mutter kocht.\n"));
    CHECK(contains(out, "Typical mistake:\n  Wrong: el madre\n  Right: la madre\n"));
    CHECK(contains(out, "Choose: ___ madre lee.\n        (Die Mutter liest.)\n1. El   2. La\n"));
    CHECK(contains(out, "[Rule] la vor femininen Nomen."));
    CHECK(contains(out, "Correct! La madre lee.\n-> feminin → la\n"));
    CHECK(contains(out, "Complete: Mi ___ cocina.  [Mutter]\n          (Meine Mutter kocht.)"));
    CHECK(contains(out, "Translate: Mein Vater liest."));
    CHECK(contains(out, "Your answer: mi padre »es«\nCorrect:     Mi padre »lee«.\n-> mi + Nomen\n"));
    CHECK(contains(out, "You solved 2 of 3 exercises."));
    CHECK(contains(out, "Artikel: 0 % -> 11 %"));
    const ProgressMap grammar = loadProgressFile(root.path() / "progress" / "es_grammar.tsv").progress;
    CHECK_EQ(boxOf(grammar, "articles_0004"), 1);
    CHECK_EQ(boxOf(grammar, "articles_0002"), 0);
    CHECK(grammar.count("articles_0001") == 0);  // examples have no progress
    CHECK(!std::filesystem::exists(progressFilePath(root.path(), "es_de")));  // word progress untouched
}

void testWordRoundAnnouncesAnUnlockedPack() {
    test_support::TempDir root;
    installChainData(root.path());
    installGrammarPack(root.path());
    seedFamily(root.path());
    const std::string out = runSession(root.path(), "1\n1\n1\n1\nMutter\nVater\n" + kBackToMainAndQuit);
    CHECK(contains(out, "******************************************\n*  New grammar pack: Artikel\n"
                        "*  A1 - 01 Family, menu item 4 \"Grammar\"\n******************************************\n"));
}

void testGrammarRoundJumpBackToChapter() {
    test_support::TempDir root;
    installChainData(root.path());
    installGrammarPack(root.path());
    std::filesystem::create_directories(root.path() / "progress");
    std::ofstream(root.path() / "progress" / "es_grammar.tsv") << "id\tbox\narticles_0002\t0\n";  // practised once
    const std::string out = runSession(root.path(), "1\n1\n1\n4\n1\n2\n/c\n0\n0\n0\nq\n");
    CHECK(contains(out, "1. Artikel   0 %"));  // stays unlocked although the words are in box 0
    CHECK(contains(out, "[Info] Round stopped. The current exercise was not graded."));
    CHECK_EQ(countOf(out, "--- A1 - 01 Family (ES -> DE) ---"), 2u);  // back in the chapter menu
    CHECK_EQ(countOf(out, "--- Grammar: A1 - 01 Family ---"), 1u);  // directly, not through the pack list
    CHECK_EQ(countOf(out, "--- Artikel --- "), 1u);
}

void testGrammarRoundJumpToMainMenu() {
    test_support::TempDir root;
    installChainData(root.path());
    installGrammarPack(root.path());
    std::filesystem::create_directories(root.path() / "progress");
    std::ofstream(root.path() / "progress" / "es_grammar.tsv") << "id\tbox\narticles_0002\t0\n";
    const std::string out = runSession(root.path(), "1\n1\n1\n4\n1\n2\n2\n/m\nq\n");
    CHECK(contains(out, "You solved 1 of 1 exercises."));
    CHECK_EQ(countOf(out, "--- Main menu ---"), 2u);
    CHECK_EQ(boxOf(loadProgressFile(root.path() / "progress" / "es_grammar.tsv").progress, "articles_0004"), 1);
}

} // namespace

int main() {
    testLockedGrammarPack();
    testGrammarPackReadAndPractise();
    testWordRoundAnnouncesAnUnlockedPack();
    testGrammarRoundJumpBackToChapter();
    testGrammarRoundJumpToMainMenu();
    testGapRoundWithChoicesSavesOnlyGapProgress();
    testGapRoundTypingFromBoxTwo();
    testGapRoundJumpSavesNothingUnanswered();
    testInvalidGapProgressBlocksLevelMode();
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
    testJumpBarIsShownInEveryMenu();
    testMainMenuHasNoQuitNumber();
    testQuitFromChapterMenu();
    testMainMenuFromChapterMenu();
    testLevelFromChapterMenuShowsItsChapterList();
    testChapterJumpWithoutTargetOpensHighestUnlocked();
    testLevelJumpWithoutTargetOpensHighestUnlockedLevel();
    testJumpsUseTheRememberedChapterAndLevel();
    testRememberedChapterLockedInOtherDirection();
    testProgressIsSavedBeforeAJump();
    testInvalidShortcutIsRejected();
    testJumpWithoutWordListsReturnsToMainMenu();
    testBoxPromptJumpsInLevelMode();
    testChapterJumpFromMyWords();
    testQuizJumpSavesTheRoundFirst();
    testQuizJumpToChapterAndLevel();
    return test_support::summary();
}
