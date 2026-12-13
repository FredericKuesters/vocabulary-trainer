// Proof that a new target language works without code changes: the invented language "xx"
// ("Testish") from tests/fixtures/data/xx/language.tsv has its own articles (ka, lo; required),
// its own spelling rule (q may be written kw) and its own accents (â, ŷ).
#include "Engine/AnswerCheck.h"
#include "Presentation/App.h"
#include "Storage/MyWordsStore.h"
#include "Storage/WordListFiles.h"
#include "test_profiles.h"
#include "test_support.h"

#include <fstream>
#include <sstream>

namespace {

const LanguageProfile kTestish = loadLanguageProfile(test_profiles::fixtureData(), "xx").profile;

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

std::string firstLine(const std::filesystem::path& path) {
    std::ifstream file(path);
    std::string line;
    std::getline(file, line);
    return line;
}

// Starts a session with German, Spanish and Testish, switches to Testish (language 2) and
// runs `input` from the main menu.
std::string runTestishSession(const std::filesystem::path& root, const std::string& input) {
    test_profiles::installFixtureProfiles(root, {"de", "es", "xx"});
    SessionStart start = startSession(root);
    if (!start.ok) return "SESSION START FAILED";
    std::istringstream in("4\n2\n" + input);
    std::ostringstream out;
    runApp(start.session, in, out);
    return out.str();
}

// My Words: add one word, then back (0).
std::string addWord(const std::string& testishWord, const std::string& germanWord) {
    return "2\n2\n" + testishWord + "\n" + germanWord + "\nFamilie\nKa mâtra koqa.\nDie Mutter kocht.\n0\n";
}

// Learn box 0 in the current direction with one answer.
std::string learnOnce(const std::string& answer) {
    return "2\n1\n0\n" + answer + "\n0\n";
}

// ---------- answer rules straight from the profile ----------

void testTestishAnswerRules() {
    CHECK(checkAnswer("ka mâtra", "ka mâtra", kTestish) == AnswerResult::Correct);
    CHECK(checkAnswer("mâtra", "ka mâtra", kTestish) == AnswerResult::Wrong);           // article required
    CHECK(checkAnswer("lo mâtra", "ka mâtra", kTestish) == AnswerResult::Wrong);        // wrong article
    CHECK(checkAnswer("ka matra", "ka mâtra", kTestish) == AnswerResult::AlmostCorrect);
    CHECK(checkAnswer("lo kwolo", "lo qolo", kTestish) == AnswerResult::Correct);       // spelling q = kw
    CHECK(checkAnswer("LO ŶOLO", "lo ŷolo", kTestish) == AnswerResult::Correct);        // Latin Extended-A
    CHECK(checkAnswer("lo yolo", "lo ŷolo", kTestish) == AnswerResult::AlmostCorrect);
    CHECK(checkAnswer("ka mâtra", "lo pâtro | ka mâtra", kTestish) == AnswerResult::Correct);
}

void testTestishWordListsLoad() {
    const LevelLoadResult level = loadLevel(test_profiles::fixtureData(), "xx", "A1");
    CHECK(level.errors.empty());
    CHECK_EQ(level.chapters.size(), 1u);
    CHECK_EQ(level.chapters.at(0).terms.at(0).word, std::string("ka mâtra"));
}

// ---------- whole sessions ----------

void testTestishSessionUsesItsOwnFilesAndTexts() {
    test_support::TempDir root;
    const std::string out = runTestishSession(root.path(), addWord("ka mâtra", "die Mutter") + learnOnce("Mutter") + "q\n");
    CHECK(contains(out, "Language: Testish (XX)   Direction: XX -> DE"));
    CHECK(contains(out, "--- My Words (Testish - German) ---"));
    CHECK(contains(out, "Testish word: "));
    CHECK(contains(out, "Testish example sentence (optional): "));
    CHECK(contains(out, "Your answer (German)"));
    CHECK(contains(out, "You knew 1 of 1 words."));  // German article optional

    const auto wordFile = root.path() / "user" / "my_words_xx_de.tsv";
    CHECK(std::filesystem::exists(wordFile));
    CHECK_EQ(firstLine(wordFile), std::string("id\txx_word\tde_word\thint\txx_example\tde_example"));
    CHECK(std::filesystem::exists(root.path() / "progress" / "xx_de.tsv"));
    CHECK(!std::filesystem::exists(root.path() / "user" / "my_words_es_de.tsv"));  // Spanish untouched

    const MyWordsLoad load = loadMyWordsData(root.path(), "xx", "de");
    CHECK(load.ok);
    CHECK_EQ(boxOf(load.data.targetToNative, "custom_0001"), 1);
}

void testTestishRulesApplyWhenAnsweringInTestish() {
    // Switch direction (2) to DE -> XX, then answer in Testish.
    const struct {
        std::string answer;
        std::string expectedText;
        int expectedBox;
    } cases[] = {
        {"ka mâtra", "Correct!", 1},
        {"mâtra", "Wrong. Correct answer: ka mâtra", 0},
        {"ka matra", "Almost - check the accents. Correct answer: ka mâtra", 0},
    };
    for (const auto& c : cases) {
        test_support::TempDir root;
        const std::string out = runTestishSession(root.path(), addWord("ka mâtra", "die Mutter") + "3\n" + learnOnce(c.answer) + "q\n");
        CHECK(contains(out, "Your answer (Testish)"));
        CHECK(contains(out, c.expectedText));
        const MyWordsLoad load = loadMyWordsData(root.path(), "xx", "de");
        CHECK_EQ(boxOf(load.data.nativeToTarget, "custom_0001"), c.expectedBox);
        CHECK(std::filesystem::exists(root.path() / "progress" / "de_xx.tsv"));
    }
}

void testTestishSpellingRuleInSession() {
    test_support::TempDir root;
    const std::string out = runTestishSession(root.path(), addWord("lo qolo", "der Hof") + "3\n" + learnOnce("lo kwolo") + "q\n");
    CHECK(contains(out, "Correct!"));
}

} // namespace

int main() {
    testTestishAnswerRules();
    testTestishWordListsLoad();
    testTestishSessionUsesItsOwnFilesAndTexts();
    testTestishRulesApplyWhenAnsweringInTestish();
    testTestishSpellingRuleInSession();
    return test_support::summary();
}
