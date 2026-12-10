// End-to-end tests: whole console sessions through runApp with a temporary project folder.
#include "Presentation/App.h"
#include "Storage/MyWordsStore.h"
#include "test_profiles.h"
#include "test_support.h"

#include <fstream>
#include <sstream>

namespace {

// Runs one program session. The folder gets the German and Spanish fixture profiles first.
std::string runSession(const std::filesystem::path& root, const std::string& input) {
    test_profiles::installFixtureProfiles(root, {"de", "es"});
    SessionStart start = startSession(root);
    if (!start.ok) return "SESSION START FAILED";
    std::istringstream in(input);
    std::ostringstream out;
    runApp(start.session, in, out);
    return out.str();
}

MyWordsLoad loadSpanish(const std::filesystem::path& root) {
    return loadMyWordsData(root, "es", "de");
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::stringstream content;
    content << file.rdbuf();
    return content.str();
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// Main menu: 2 My Words, 5 quit; My Words: 2 add -> 5 fields -> 0 back
const std::string kAddPerro = "2\n2\nel perro\nder Hund\nHaustier\nEl perro duerme.\nDer Hund schläft.\n0\n";

void testEndOfInputQuits() {
    test_support::TempDir root;
    CHECK(contains(runSession(root.path(), ""), "[Info] Goodbye!"));
}

void testAddWordCreatesUserFile() {
    test_support::TempDir root;
    const std::string out = runSession(root.path(), kAddPerro + "5\n");
    CHECK(contains(out, "[Success] Word added (custom_0001)."));
    const MyWordsLoad load = loadSpanish(root.path());
    CHECK(load.ok);
    CHECK_EQ(load.data.words.size(), 1u);
    CHECK_EQ(load.data.words.at(0).nativeExample, std::string("Der Hund schläft."));
    CHECK(!std::filesystem::exists(root.path() / "data" / "es" / "A1"));  // nothing is written to data/
}

void testLearnBothDirectionsHasSeparateProgress() {
    test_support::TempDir root;
    // ES -> DE: box 0, answer without article -> box 1
    // switch direction (2), DE -> ES: box 0, answer without article -> wrong, stays 0
    const std::string input = kAddPerro + "2\n1\n0\nHund\n0\n3\n2\n1\n0\nperro\n0\n5\n";
    const std::string out = runSession(root.path(), input);
    CHECK(contains(out, "You knew 1 of 1 words."));
    CHECK(contains(out, "You knew 0 of 1 words."));
    CHECK(contains(out, "ES -> DE 17 % | DE -> ES 0 %"));  // 1 / (1 * 6)
    CHECK(contains(out, "Example: El perro duerme."));

    const MyWordsLoad load = loadSpanish(root.path());
    CHECK_EQ(boxOf(load.data.targetToNative, "custom_0001"), 1);
    CHECK_EQ(boxOf(load.data.nativeToTarget, "custom_0001"), 0);
}

void testAccentMistakeIsReported() {
    test_support::TempDir root;
    const std::string input = "2\n2\nel café\nder Kaffee\n\n\n\n0\n3\n2\n1\n0\nel cafe\n0\n5\n";
    const std::string out = runSession(root.path(), input);
    CHECK(contains(out, "Almost - check the accents. Correct answer: el café"));
    CHECK(contains(out, "(1 almost - check the accents)"));
}

void testInvalidBoxAndEmptyBox() {
    test_support::TempDir root;
    const std::string out = runSession(root.path(), kAddPerro + "2\n1\n9\n1\n4\n0\n5\n");
    CHECK(contains(out, "[Error] Please choose a box from 0 to 6."));
    CHECK(contains(out, "[Info] Box 4 is empty."));
}

void testEditWordSavesField() {
    test_support::TempDir root;
    // My Words: 3 edit, search "perro", pick 1, field 3 (hint), new value, 0 back
    const std::string input = kAddPerro + "2\n3\nperro\n1\n3\nTier, bellt\n0\n0\n5\n";
    runSession(root.path(), input);
    const MyWordsLoad load = loadSpanish(root.path());
    CHECK_EQ(load.data.words.at(0).hint, std::string("Tier, bellt"));
}

void testDeleteNeedsConfirmationAndRemovesProgress() {
    test_support::TempDir root;
    // learn once so both progress files exist
    const std::string learnBoth = "2\n1\n0\nHund\n0\n3\n2\n1\n0\nel perro\n0\n";
    runSession(root.path(), kAddPerro + learnBoth + "5\n");

    const std::string answerNo = "2\n4\n\n1\nn\n0\n5\n";
    CHECK(contains(runSession(root.path(), answerNo), "[Info] Nothing deleted."));
    CHECK_EQ(loadSpanish(root.path()).data.words.size(), 1u);

    const std::string answerYes = "2\n4\n\n1\ny\n0\n5\n";
    const std::string out = runSession(root.path(), answerYes);
    CHECK(contains(out, "Delete 'el perro - der Hund'? (y/n)"));
    CHECK(contains(out, "[Success] Word deleted."));
    const MyWordsLoad load = loadSpanish(root.path());
    CHECK(load.data.words.empty());
    CHECK(load.data.targetToNative.empty());
    CHECK(load.data.nativeToTarget.empty());
}

void testInvalidFileIsNeverOverwritten() {
    test_support::TempDir root;
    const auto path = root.path() / "user" / "my_words_es_de.tsv";
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path) << "broken header\n";

    const std::string out = runSession(root.path(), kAddPerro + "5\n");
    CHECK(contains(out, "My Words cannot be opened because a file is invalid"));
    CHECK_EQ(readFile(path), std::string("broken header\n"));
}

void testIdsContinueAfterRestart() {
    test_support::TempDir root;
    runSession(root.path(), kAddPerro + "5\n");
    const std::string out = runSession(root.path(), "2\n2\nel gato\ndie Katze\n\n\n\n0\n5\n");
    CHECK(contains(out, "Word added (custom_0002)"));
    CHECK(contains(out, "2 words"));
    CHECK(contains(out, "1 word |"));
}

void testStartFailsWithoutProfiles() {
    test_support::TempDir root;
    const SessionStart noNative = startSession(root.path());
    CHECK(!noNative.ok);
    CHECK(noNative.errors.at(0).find("Native language profile") != std::string::npos);

    test_profiles::installFixtureProfiles(root.path(), {"de"});
    const SessionStart noTarget = startSession(root.path());
    CHECK(!noTarget.ok);
    CHECK(noTarget.errors.at(0).find("No target language found") != std::string::npos);
}

void testMenuTextsComeFromProfiles() {
    test_support::TempDir root;
    const std::string out = runSession(root.path(), "2\n2\nel perro\nder Hund\n\n\n\n0\n5\n");
    CHECK(contains(out, "Language: Spanish (ES)   Direction: ES -> DE"));
    CHECK(contains(out, "--- My Words (Spanish - German) ---"));
    CHECK(contains(out, "Spanish word: "));
    CHECK(contains(out, "Hint (German, must not reveal the answer)"));
}

void testMyWordsCollisionAcceptsBothAnswers() {
    test_support::TempDir root;
    // Two own words with the same Spanish word; ES -> DE, box 0, answer "Zeit" for both cards.
    const std::string input = "2\n2\nel tiempo\ndas Wetter\n\n\n\n2\nel tiempo\ndie Zeit\n\n\n\n"
                              "1\n0\nZeit\nZeit\n0\n5\n";
    const std::string out = runSession(root.path(), input);
    CHECK(contains(out, "You knew 2 of 2 words."));
    CHECK(contains(out, "This card: das Wetter (also accepted: die Zeit)"));
    const MyWordsLoad load = loadSpanish(root.path());
    CHECK_EQ(boxOf(load.data.targetToNative, "custom_0001"), 1);
    CHECK_EQ(boxOf(load.data.targetToNative, "custom_0002"), 1);
}

void testSwitchLanguageWithOneTarget() {
    test_support::TempDir root;
    const std::string out = runSession(root.path(), "4\n5\n");
    CHECK(contains(out, "[Info] Only one target language is available (Spanish)."));
}

void testSwitchLanguageChoosesOtherTarget() {
    test_support::TempDir root;
    test_profiles::installFixtureProfiles(root.path(), {"xx"});
    const std::string out = runSession(root.path(), "4\n9\n4\n0\n4\n2\n5\n");
    CHECK(contains(out, "1. Spanish (es)  <- current"));
    CHECK(contains(out, "2. Testish (xx)"));
    CHECK(contains(out, "[Error] Invalid choice!"));
    CHECK(contains(out, "[Info] Language is now Testish."));
    CHECK(contains(out, "Language: Testish (XX)   Direction: XX -> DE"));
}

// ---------- menu jumps in My Words and the language switch ----------

const std::string kBar = "[q] Quit  [m] Main menu  [l] Level  [c] Chapter";

std::size_t countOf(const std::string& text, const std::string& part) {
    std::size_t count = 0;
    for (std::size_t pos = text.find(part); pos != std::string::npos; pos = text.find(part, pos + 1)) ++count;
    return count;
}

// Writes `count` own words w01 ... directly to the user file (ES - DE).
void writeManyWords(const std::filesystem::path& root, std::size_t count) {
    const auto path = root / "user" / "my_words_es_de.tsv";
    std::filesystem::create_directories(path.parent_path());
    std::ofstream file(path);
    file << "id\tes_word\tde_word\thint\tes_example\tde_example\n";
    for (std::size_t i = 1; i <= count; ++i) {
        const std::string n = (i < 10 ? "0" : "") + std::to_string(i);
        file << "custom_00" << n << "\tel w" << n << "\tdas W" << n << "\t\t\t\n";
    }
}

void testMyWordsMenuBackIsZeroAndShowsBar() {
    test_support::TempDir root;
    const std::string out = runSession(root.path(), "2\n0\nq\n");
    CHECK(contains(out, "4. Delete word\n0. Back\n" + kBar + "\nYour choice: "));
    CHECK_EQ(countOf(out, "--- Main menu ---"), 2u);
    CHECK(contains(out, "[Info] Goodbye!"));
}

void testJumpsFromMyWordsMenu() {
    test_support::TempDir root;
    const std::string toMain = runSession(root.path(), "2\nm\nq\n");
    CHECK_EQ(countOf(toMain, "--- Main menu ---"), 2u);
    const std::string quit = runSession(root.path(), "2\nq\n");
    CHECK_EQ(countOf(quit, "--- Main menu ---"), 1u);
    CHECK(contains(quit, "[Info] Goodbye!"));
}

void testBoxPromptShowsBarAndAcceptsJumps() {
    test_support::TempDir root;
    const std::string out = runSession(root.path(), kAddPerro + "2\n1\nm\nq\n");
    CHECK(contains(out, kBar + "\nWhich box do you want to learn? (0-6): "));
    CHECK_EQ(countOf(out, "--- Main menu ---"), 3u);
    CHECK(!contains(out, "Word: el perro"));
}

void testWordListPagesWithArrowsAndBackWithZero() {
    test_support::TempDir root;
    writeManyWords(root.path(), 21);
    // edit, empty search, next page, previous page, old 'n' (invalid now), 0 back, 0 back, quit
    const std::string out = runSession(root.path(), "2\n3\n\n>\n<\nn\n0\n0\n5\n");
    CHECK(contains(out, "Enter a number, '>' next page, '<' previous page, 0 = back: "));
    CHECK(contains(out, "\n" + kBar + "\nEnter a number"));
    CHECK(contains(out, "--- Words (page 2) ---\n21. el w21 - das W21"));
    CHECK_EQ(countOf(out, "--- Words (page 1) ---"), 3u);
    CHECK_EQ(countOf(out, "[Error] Invalid input!"), 1u);
    CHECK(!contains(out, "--- Edit "));
    CHECK_EQ(countOf(out, "--- My Words ("), 2u);  // 0 in the word list goes back to My Words
}

void testWordListAndEditMenuJumps() {
    test_support::TempDir root;
    writeManyWords(root.path(), 3);
    const std::string fromList = runSession(root.path(), "2\n3\n\nm\nq\n");
    CHECK_EQ(countOf(fromList, "--- Main menu ---"), 2u);
    const std::string fromEdit = runSession(root.path(), "2\n3\n\n2\nq\n");
    CHECK(contains(fromEdit, "5. German example: (empty)\n0. Back\n" + kBar + "\nYour choice: "));
    CHECK_EQ(countOf(fromEdit, "--- Main menu ---"), 1u);
    CHECK(contains(fromEdit, "[Info] Goodbye!"));
    const std::string back = runSession(root.path(), "2\n3\n\n2\n0\n0\n5\n");
    CHECK_EQ(countOf(back, "--- My Words ("), 2u);  // 0 in the edit menu goes back to My Words
}

void testFormsAndQuestionsHaveNoShortcuts() {
    test_support::TempDir root;
    // Add form: "q" is the Spanish word; search line: "m" is a search term;
    // yes/no question: "q" is asked again, then "n".
    const std::string out = runSession(root.path(), "2\n2\nq\ndas Q\n\n\n\n3\nm\n4\n\n1\nq\nn\n0\n5\n");
    CHECK(contains(out, "[Success] Word added (custom_0001)."));
    CHECK_EQ(loadSpanish(root.path()).data.words.at(0).targetWord, std::string("q"));
    CHECK(contains(out, "[Info] No word matches \"m\"."));
    CHECK(contains(out, "[Info] Nothing deleted."));
    CHECK_EQ(loadSpanish(root.path()).data.words.size(), 1u);
    CHECK_EQ(countOf(out, kBar + "\nYour choice: "), 6u);  // forms and questions show no bar
}

void testLanguageSwitchShowsBarAndAcceptsJumps() {
    test_support::TempDir root;
    test_profiles::installFixtureProfiles(root.path(), {"xx"});
    const std::string out = runSession(root.path(), "4\nm\n4\nq\n");
    CHECK(contains(out, kBar + "\nChoose a language (0 to cancel): "));
    CHECK_EQ(countOf(out, "--- Main menu ---"), 2u);
    CHECK(contains(out, "Language: Spanish (ES)"));
    CHECK(!contains(out, "Language is now"));
    CHECK(contains(out, "[Info] Goodbye!"));
}

void testMyWordsQuizJumpSavesAnsweredWords() {
    test_support::TempDir root;
    writeManyWords(root.path(), 2);
    // Learn box 0 (random order): answer the first word wrong, then /q. Exactly one word is
    // graded and the progress file is written before the program ends.
    const std::string out = runSession(root.path(), "2\n1\n0\nx\n/q\n");
    CHECK(contains(out, "[Info] Quiz stopped. The current word was not graded."));
    CHECK(contains(out, "You knew 0 of 1 words."));
    CHECK(contains(out, "[Info] Goodbye!"));
    CHECK(std::filesystem::exists(root.path() / "progress" / "es_de.tsv"));
}

} // namespace

int main() {
    testSwitchLanguageWithOneTarget();
    testMyWordsCollisionAcceptsBothAnswers();
    testSwitchLanguageChoosesOtherTarget();
    testStartFailsWithoutProfiles();
    testMenuTextsComeFromProfiles();
    testEndOfInputQuits();
    testAddWordCreatesUserFile();
    testLearnBothDirectionsHasSeparateProgress();
    testAccentMistakeIsReported();
    testInvalidBoxAndEmptyBox();
    testEditWordSavesField();
    testDeleteNeedsConfirmationAndRemovesProgress();
    testInvalidFileIsNeverOverwritten();
    testIdsContinueAfterRestart();
    testMyWordsMenuBackIsZeroAndShowsBar();
    testJumpsFromMyWordsMenu();
    testBoxPromptShowsBarAndAcceptsJumps();
    testWordListPagesWithArrowsAndBackWithZero();
    testWordListAndEditMenuJumps();
    testFormsAndQuestionsHaveNoShortcuts();
    testLanguageSwitchShowsBarAndAcceptsJumps();
    testMyWordsQuizJumpSavesAnsweredWords();
    return test_support::summary();
}
