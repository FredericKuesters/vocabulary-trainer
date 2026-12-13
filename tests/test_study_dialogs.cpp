// Tests for src/Presentation/StudyQuiz.* and src/Presentation/MyWordsDialogs.*
#include "Presentation/ConsoleInput.h"
#include "Presentation/MyWordsDialogs.h"
#include "Presentation/Navigation.h"
#include "Presentation/StudyQuiz.h"
#include "test_profiles.h"
#include "test_support.h"

#include <sstream>

namespace {

const LanguageProfiles kProfiles = test_profiles::shippedProfiles();
const LanguageNames kNames{"Spanish", "German"};

StudyItem item(const std::string& id, const std::string& question, const std::string& answer,
               const std::string& language) {
    StudyItem i;
    i.id = id;
    i.question = question;
    i.answer = answer;
    i.hint = "Haustier";
    i.questionExample = "QUESTION-EXAMPLE";
    i.answerExample = "ANSWER-EXAMPLE";
    i.answerLanguage = language;
    return i;
}

// ---------- quiz ----------

void testQuizGradesAndRecordsProgress() {
    const std::vector<StudyItem> items = {
        item("custom_0001", "der Hund", "el perro", "es"),
        item("custom_0002", "der Kaffee", "el café", "es"),
        item("custom_0003", "die Katze", "el gato", "es"),
    };
    ProgressMap progress = {{"custom_0001", 2}, {"custom_0002", 4}, {"custom_0003", 0}};
    std::istringstream in("EL PERRO\nel cafe\nel perro\n");
    std::ostringstream out;
    const StudySummary summary = runStudyQuiz(items, progress, kProfiles, in, out);

    CHECK_EQ(summary.answered, 3u);
    CHECK_EQ(summary.correct, 1u);
    CHECK_EQ(summary.almost, 1u);
    CHECK(!summary.cancelled);
    CHECK_EQ(boxOf(progress, "custom_0001"), 3);  // correct
    CHECK_EQ(boxOf(progress, "custom_0002"), 1);  // almost = wrong
    CHECK_EQ(boxOf(progress, "custom_0003"), 0);  // wrong in box 0 stays 0
    CHECK(out.str().find("Almost - check the accents. Correct answer: el café") != std::string::npos);
    CHECK(out.str().find("Wrong. Correct answer: el gato") != std::string::npos);
    CHECK(out.str().find("Your answer (Spanish)") != std::string::npos);
}

void testQuestionExampleBeforeAnswerExampleAfter() {
    const std::vector<StudyItem> items = {item("custom_0001", "el perro", "der Hund", "de")};
    ProgressMap progress;
    std::istringstream in("Hund\n");
    std::ostringstream out;
    runStudyQuiz(items, progress, kProfiles, in, out);
    const std::string text = out.str();
    const std::size_t questionExample = text.find("QUESTION-EXAMPLE");
    const std::size_t prompt = text.find("Your answer (German)");
    const std::size_t answerExample = text.find("ANSWER-EXAMPLE");
    CHECK(questionExample != std::string::npos && prompt != std::string::npos && answerExample != std::string::npos);
    CHECK(questionExample < prompt);
    CHECK(prompt < answerExample);
    CHECK_EQ(boxOf(progress, "custom_0001"), 1);  // German article may be left out
}

void testHintRequestIsNotAnAnswer() {
    std::vector<StudyItem> items = {item("custom_0001", "el perro", "der Hund", "de")};
    items.push_back(items[0]);
    items[1].id = "custom_0002";
    items[1].hint = "";
    ProgressMap progress;
    std::istringstream in("?\nder Hund\n?\nfalsch\n");
    std::ostringstream out;
    const StudySummary summary = runStudyQuiz(items, progress, kProfiles, in, out);
    CHECK_EQ(summary.answered, 2u);
    CHECK(out.str().find("[Hint] Haustier") != std::string::npos);
    CHECK(out.str().find("[Hint] No hint available.") != std::string::npos);
}

void testQuestionShowsContext() {
    std::vector<StudyItem> items = {item("verbs_0001", "sein", "ser", "es")};
    items[0].questionContext = "dauerhaft";
    items.push_back(item("verbs_0002", "haben", "tener", "es"));
    ProgressMap progress;
    std::istringstream in("ser\ntener\n");
    std::ostringstream out;
    runStudyQuiz(items, progress, kProfiles, in, out);
    CHECK(out.str().find("Word: sein (dauerhaft)\n") != std::string::npos);
    CHECK(out.str().find("Word: haben\n") != std::string::npos);  // no empty brackets
}

void testCollidingAnswersCountButProgressGoesToAskedCard() {
    std::vector<StudyItem> items = {item("weather_0001", "el tiempo", "das Wetter", "de")};
    items[0].otherAnswers = {"die Zeit"};
    ProgressMap progress = {{"weather_0001", 2}};
    std::istringstream in("Zeit\n");
    std::ostringstream out;
    const StudySummary summary = runStudyQuiz(items, progress, kProfiles, in, out);
    CHECK_EQ(summary.correct, 1u);
    CHECK_EQ(boxOf(progress, "weather_0001"), 3);
    CHECK(progress.count("time_0001") == 0);  // the colliding card is not touched
    CHECK(out.str().find("Correct! This card: das Wetter (also accepted: die Zeit)") != std::string::npos);
}

void testCollisionResultTexts() {
    std::vector<StudyItem> items = {item("a", "der Kaffee", "el café", "es"), item("b", "der Kaffee", "el café", "es")};
    items[0].otherAnswers = {"el cortado"};
    items[1].otherAnswers = {"el cortado"};
    ProgressMap progress;
    std::istringstream in("el cortádo\nel té\n");
    std::ostringstream out;
    runStudyQuiz(items, progress, kProfiles, in, out);
    CHECK(out.str().find("Almost - check the accents. This card: el café (also accepted: el cortado)") != std::string::npos);
    CHECK(out.str().find("Wrong. This card: el café (also accepted: el cortado)") != std::string::npos);
}

// KI-3 (ported): end of input cancels the quiz; the current item keeps its box.
void testQuizEndOfInputKeepsBox() {
    const std::vector<StudyItem> items = {
        item("custom_0001", "el perro", "der Hund", "de"),
        item("custom_0002", "el gato", "die Katze", "de"),
    };
    ProgressMap progress = {{"custom_0001", 3}, {"custom_0002", 3}};
    std::istringstream in("Hund\n?\n");
    std::ostringstream out;
    const StudySummary summary = runStudyQuiz(items, progress, kProfiles, in, out);
    CHECK(summary.cancelled);
    CHECK_EQ(summary.answered, 1u);
    CHECK_EQ(boxOf(progress, "custom_0001"), 4);
    CHECK_EQ(boxOf(progress, "custom_0002"), 3);
}

// ---------- new word ----------

void testReadNewMyWord() {
    std::istringstream in("  el perro \nder Hund\nHaustier\nEl perro duerme.\n\n");
    std::ostringstream out;
    const std::optional<MyWord> word = readNewMyWord("custom_0007", kNames, in, out);
    CHECK(word.has_value());
    const MyWord w = word.value_or(MyWord{});
    CHECK_EQ(w.id, std::string("custom_0007"));
    CHECK_EQ(w.targetWord, std::string("el perro"));  // trimmed
    CHECK_EQ(w.nativeWord, std::string("der Hund"));
    CHECK_EQ(w.hint, std::string("Haustier"));
    CHECK_EQ(w.targetExample, std::string("El perro duerme."));
    CHECK(w.nativeExample.empty());
    CHECK(out.str().find("Spanish word: ") != std::string::npos);
}

void testNewWordRequiresBothWordsAndRejectsTabs() {
    std::istringstream in("\n   \nel\tperro\nel perro\n\nder Hund\n\n\n\n");
    std::ostringstream out;
    const std::optional<MyWord> word = readNewMyWord("custom_0001", kNames, in, out);
    CHECK(word.has_value());
    CHECK_EQ(word.value_or(MyWord{}).targetWord, std::string("el perro"));
    CHECK_EQ(word.value_or(MyWord{}).nativeWord, std::string("der Hund"));
    CHECK(out.str().find("[Error] This field must not be empty.") != std::string::npos);
    CHECK(out.str().find("[Error] Tabs are not allowed.") != std::string::npos);
}

// KI-1 (ported): after a menu choice the first field is not lost.
void testNewWordAfterMenuChoiceKeepsFirstField() {
    std::istringstream in("2\nel gato\ndie Katze\n\n\n\n");
    std::ostringstream out;
    CHECK_EQ(readMenuChoice(in, out).number, 2);
    CHECK_EQ(readNewMyWord("custom_0001", kNames, in, out).value_or(MyWord{}).targetWord, std::string("el gato"));
}

// KI-3 (ported): end of input while adding a word adds nothing.
void testNewWordEndOfInput() {
    std::istringstream in("el gato\ndie Katze\n");
    std::ostringstream out;
    CHECK(!readNewMyWord("custom_0001", kNames, in, out).has_value());
}

// ---------- edit ----------

void testEditMyWordField() {
    MyWord word{"custom_0001", "el perro", "der Hund", "", "", ""};
    std::istringstream in("Tier, bellt\n");
    std::ostringstream out;
    CHECK(editMyWordField(word, 3, kNames, in, out) == FieldEdit::Changed);
    CHECK_EQ(word.hint, std::string("Tier, bellt"));
    CHECK(out.str().find("Current: (empty)") != std::string::npos);

    std::istringstream invalid("x\n");
    CHECK(editMyWordField(word, 6, kNames, invalid, out) == FieldEdit::InvalidChoice);
    CHECK(editMyWordField(word, 0, kNames, invalid, out) == FieldEdit::InvalidChoice);
}

void testEditRequiredFieldCannotBeEmptied() {
    MyWord word{"custom_0001", "el perro", "der Hund", "", "", ""};
    std::istringstream in("\nla perra\n");
    std::ostringstream out;
    CHECK(editMyWordField(word, 1, kNames, in, out) == FieldEdit::Changed);
    CHECK_EQ(word.targetWord, std::string("la perra"));
}

// KI-3 (ported): end of input while editing leaves the word unchanged.
void testEditEndOfInputKeepsWord() {
    MyWord word{"custom_0001", "el perro", "der Hund", "Haustier", "", ""};
    std::istringstream in("");
    std::ostringstream out;
    CHECK(editMyWordField(word, 2, kNames, in, out) == FieldEdit::Cancelled);
    CHECK_EQ(word.nativeWord, std::string("der Hund"));
}

// ---------- yes / no ----------

void testAskYesNo() {
    std::ostringstream out;
    std::istringstream yes("y\n");
    CHECK(askYesNo("Delete?", yes, out) == std::optional<bool>(true));
    std::istringstream upper(" YES \n");
    CHECK(askYesNo("Delete?", upper, out) == std::optional<bool>(true));
    std::istringstream no("n\n");
    CHECK(askYesNo("Delete?", no, out) == std::optional<bool>(false));
    std::istringstream retry("maybe\n\nno\n");
    CHECK(askYesNo("Delete?", retry, out) == std::optional<bool>(false));
    std::istringstream ended("maybe\n");
    CHECK(!askYesNo("Delete?", ended, out).has_value());
}

// ---------- quiz shortcuts ----------

void testQuizJumpStopsWithoutGrading() {
    const std::vector<StudyItem> items = {
        item("custom_0001", "der Hund", "el perro", "es"),
        item("custom_0002", "die Katze", "el gato", "es"),
        item("custom_0003", "der Kaffee", "el café", "es"),
    };
    ProgressMap progress = {{"custom_0002", 3}};
    std::istringstream in("el perro\n /M \nel café\n");
    std::ostringstream out;
    const StudySummary summary = runStudyQuiz(items, progress, kProfiles, in, out);
    CHECK(summary.jump == Jump::MainMenu);
    CHECK(!summary.cancelled);
    CHECK_EQ(summary.answered, 1u);
    CHECK_EQ(boxOf(progress, "custom_0001"), 1);   // answered before the jump
    CHECK_EQ(boxOf(progress, "custom_0002"), 3);   // asked when jumping: not graded
    CHECK_EQ(boxOf(progress, "custom_0003"), 0);   // never asked
    CHECK(out.str().find("Word: die Katze") != std::string::npos);
    CHECK(out.str().find("Word: der Kaffee") == std::string::npos);
    CHECK(out.str().find("[/q] Quit  [/m] Main menu  [/l] Level  [/c] Chapter") != std::string::npos);
}

void testQuizJumpAsFirstAnswer() {
    const std::vector<StudyItem> items = {item("custom_0001", "der Hund", "el perro", "es")};
    ProgressMap progress;
    std::istringstream in("/q\n");
    std::ostringstream out;
    const StudySummary summary = runStudyQuiz(items, progress, kProfiles, in, out);
    CHECK(summary.jump == Jump::Quit);
    CHECK_EQ(summary.answered, 0u);
    CHECK(progress.empty());
}

void testPlainLetterIsAnAnswerInTheQuiz() {
    const std::vector<StudyItem> items = {item("custom_0001", "der Hund", "el perro", "es")};
    ProgressMap progress;
    std::istringstream in("q\n");
    std::ostringstream out;
    const StudySummary summary = runStudyQuiz(items, progress, kProfiles, in, out);
    CHECK(summary.jump == Jump::None);
    CHECK_EQ(summary.answered, 1u);
    CHECK(out.str().find("Wrong. Correct answer: el perro") != std::string::npos);
}

void testEmptyQuizShowsNoBar() {
    ProgressMap progress;
    std::istringstream in("");
    std::ostringstream out;
    const StudySummary summary = runStudyQuiz({}, progress, kProfiles, in, out);
    CHECK(summary.jump == Jump::None);
    CHECK(out.str().empty());
}

} // namespace

int main() {
    testQuizGradesAndRecordsProgress();
    testQuestionExampleBeforeAnswerExampleAfter();
    testHintRequestIsNotAnAnswer();
    testQuestionShowsContext();
    testCollidingAnswersCountButProgressGoesToAskedCard();
    testCollisionResultTexts();
    testQuizEndOfInputKeepsBox();
    testReadNewMyWord();
    testNewWordRequiresBothWordsAndRejectsTabs();
    testNewWordAfterMenuChoiceKeepsFirstField();
    testNewWordEndOfInput();
    testEditMyWordField();
    testEditRequiredFieldCannotBeEmptied();
    testEditEndOfInputKeepsWord();
    testAskYesNo();
    testQuizJumpStopsWithoutGrading();
    testQuizJumpAsFirstAnswer();
    testPlainLetterIsAnAnswerInTheQuiz();
    testEmptyQuizShowsNoBar();
    return test_support::summary();
}
