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

// Main menu: 1 My Words; My Words: 2 add -> 5 fields -> 5 back; 3 quit
const std::string kAddPerro = "2\n2\nel perro\nder Hund\nHaustier\nEl perro duerme.\nDer Hund schläft.\n5\n";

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
    const std::string input = kAddPerro + "2\n1\n0\nHund\n5\n3\n2\n1\n0\nperro\n5\n5\n";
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
    const std::string input = "2\n2\nel café\nder Kaffee\n\n\n\n5\n3\n2\n1\n0\nel cafe\n5\n5\n";
    const std::string out = runSession(root.path(), input);
    CHECK(contains(out, "Almost - check the accents. Correct answer: el café"));
    CHECK(contains(out, "(1 almost - check the accents)"));
}

void testInvalidBoxAndEmptyBox() {
    test_support::TempDir root;
    const std::string out = runSession(root.path(), kAddPerro + "2\n1\n9\n1\n4\n5\n5\n");
    CHECK(contains(out, "[Error] Please choose a box from 0 to 6."));
    CHECK(contains(out, "[Info] Box 4 is empty."));
}

void testEditWordSavesField() {
    test_support::TempDir root;
    // My Words: 3 edit, search "perro", pick 1, field 3 (hint), new value, 6 back
    const std::string input = kAddPerro + "2\n3\nperro\n1\n3\nTier, bellt\n6\n5\n5\n";
    runSession(root.path(), input);
    const MyWordsLoad load = loadSpanish(root.path());
    CHECK_EQ(load.data.words.at(0).hint, std::string("Tier, bellt"));
}

void testDeleteNeedsConfirmationAndRemovesProgress() {
    test_support::TempDir root;
    // learn once so both progress files exist
    const std::string learnBoth = "2\n1\n0\nHund\n5\n3\n2\n1\n0\nel perro\n5\n";
    runSession(root.path(), kAddPerro + learnBoth + "5\n");

    const std::string answerNo = "2\n4\n\n1\nn\n5\n5\n";
    CHECK(contains(runSession(root.path(), answerNo), "[Info] Nothing deleted."));
    CHECK_EQ(loadSpanish(root.path()).data.words.size(), 1u);

    const std::string answerYes = "2\n4\n\n1\ny\n5\n5\n";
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
    const std::string out = runSession(root.path(), "2\n2\nel gato\ndie Katze\n\n\n\n5\n5\n");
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
    const std::string out = runSession(root.path(), "2\n2\nel perro\nder Hund\n\n\n\n5\n5\n");
    CHECK(contains(out, "Language: Spanish (ES)   Direction: ES -> DE"));
    CHECK(contains(out, "--- My Words (Spanish - German) ---"));
    CHECK(contains(out, "Spanish word: "));
    CHECK(contains(out, "Hint (German, must not reveal the answer)"));
}

void testMyWordsCollisionAcceptsBothAnswers() {
    test_support::TempDir root;
    // Two own words with the same Spanish word; ES -> DE, box 0, answer "Zeit" for both cards.
    const std::string input = "2\n2\nel tiempo\ndas Wetter\n\n\n\n2\nel tiempo\ndie Zeit\n\n\n\n"
                              "1\n0\nZeit\nZeit\n5\n5\n";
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
    return test_support::summary();
}
