// Tests for src/Engine/MyWords.* and src/Engine/StudyItem.*
#include "Engine/MyWords.h"
#include "Engine/StudyItem.h"
#include "test_support.h"

#include <algorithm>

namespace {

MyWord myWord(const std::string& id) {
    return MyWord{id, "el perro", "der Hund", "Haustier", "El perro duerme.", "Der Hund schläft."};
}

void testCustomIdNumber() {
    CHECK(customIdNumber("custom_0042") == std::optional<int>(42));
    CHECK(customIdNumber("custom_12345") == std::optional<int>(12345));
    CHECK(!customIdNumber("custom_"));
    CHECK(!customIdNumber("custom_12a"));
    CHECK(!customIdNumber("food_0001"));
    CHECK(!customIdNumber("custom_99999999999999"));  // too large
}

void testNextCustomId() {
    CHECK_EQ(nextCustomId({}), std::string("custom_0001"));
    CHECK_EQ(nextCustomId({myWord("custom_0001"), myWord("custom_0007")}), std::string("custom_0008"));
    CHECK_EQ(nextCustomId({myWord("custom_9999")}), std::string("custom_10000"));
    CHECK_EQ(nextCustomId({myWord("broken"), myWord("custom_0002")}), std::string("custom_0003"));
}

void testFindAndRemoveMyWord() {
    std::vector<MyWord> words = {myWord("custom_0001"), myWord("custom_0002")};
    CHECK(findMyWord(words, "custom_0002") == std::optional<std::size_t>(1));
    CHECK(!findMyWord(words, "custom_0009"));
    CHECK(removeMyWord(words, "custom_0001"));
    CHECK(!removeMyWord(words, "custom_0001"));
    CHECK_EQ(words.size(), 1u);
    CHECK_EQ(words[0].id, std::string("custom_0002"));
}

void testMyWordIdsAndBoxes() {
    const std::vector<MyWord> words = {myWord("custom_0001"), myWord("custom_0002"), myWord("custom_0003")};
    CHECK(myWordIds(words) == std::vector<std::string>({"custom_0001", "custom_0002", "custom_0003"}));
    CHECK(myWordIds({}).empty());

    const ProgressMap progress = {{"custom_0002", 3}, {"custom_0003", 9}};
    CHECK(myWordsInBox(words, progress, 0) == std::vector<std::size_t>({0}));  // no entry = box 0
    CHECK(myWordsInBox(words, progress, 3) == std::vector<std::size_t>({1}));
    CHECK(myWordsInBox(words, progress, 6) == std::vector<std::size_t>({2}));  // 9 is clamped to 6
    CHECK(myWordsInBox(words, progress, 1).empty());
}

void testSearchMyWords() {
    std::vector<MyWord> words = {myWord("custom_0001"), myWord("custom_0002")};
    words[1].targetWord = "el gato";
    words[1].nativeWord = "die Katze";
    CHECK(searchMyWords(words, "perro") == std::vector<std::size_t>({0}));
    CHECK(searchMyWords(words, "Katze") == std::vector<std::size_t>({1}));
    CHECK(searchMyWords(words, "el ") == std::vector<std::size_t>({0, 1}));
    CHECK(searchMyWords(words, "").size() == 2u);
    CHECK(searchMyWords(words, "Maus").empty());
}

void testShufflePositionsKeepsAll() {
    std::vector<std::size_t> positions = {0, 1, 2, 3, 4, 5, 6, 7};
    std::mt19937 random(7);
    shufflePositions(positions, random);
    std::vector<std::size_t> sorted = positions;
    std::sort(sorted.begin(), sorted.end());
    CHECK(sorted == std::vector<std::size_t>({0, 1, 2, 3, 4, 5, 6, 7}));
}

void testDirectionKey() {
    CHECK_EQ(directionKey("es", "de", Direction::TargetToNative), std::string("es_de"));
    CHECK_EQ(directionKey("es", "de", Direction::NativeToTarget), std::string("de_es"));
    CHECK_EQ(directionKey("xx", "de", Direction::NativeToTarget), std::string("de_xx"));
}

void testStudyItemFromMyWordBothDirections() {
    const MyWord word = myWord("custom_0001");
    const StudyItem esDe = studyItemFromMyWord(word, Direction::TargetToNative, "es", "de");
    CHECK_EQ(esDe.question, std::string("el perro"));
    CHECK_EQ(esDe.answer, std::string("der Hund"));
    CHECK_EQ(esDe.questionExample, std::string("El perro duerme."));
    CHECK_EQ(esDe.answerExample, std::string("Der Hund schläft."));
    CHECK_EQ(esDe.answerLanguage, std::string("de"));

    const StudyItem deEs = studyItemFromMyWord(word, Direction::NativeToTarget, "es", "de");
    CHECK_EQ(deEs.question, std::string("der Hund"));
    CHECK_EQ(deEs.answer, std::string("el perro"));
    CHECK_EQ(deEs.questionExample, std::string("Der Hund schläft."));
    CHECK_EQ(deEs.answerLanguage, std::string("es"));
    CHECK_EQ(deEs.id, std::string("custom_0001"));
}

void testStudyItemFromTermsUsesHintOfAnswerLanguage() {
    const Term es{"family_0001", "la madre", "feminin, regelmäßige Mehrzahl", "Mi madre cocina.", ""};
    const Term de{"family_0001", "die Mutter", "weibliches Elternteil", "Meine Mutter kocht.", ""};

    const StudyItem esDe = studyItemFromTerms(es, de, Direction::TargetToNative, "es", "de");
    CHECK_EQ(esDe.question, std::string("la madre"));
    CHECK_EQ(esDe.answer, std::string("die Mutter"));
    CHECK_EQ(esDe.hint, std::string("weibliches Elternteil"));
    CHECK_EQ(esDe.questionExample, std::string("Mi madre cocina."));

    const StudyItem deEs = studyItemFromTerms(es, de, Direction::NativeToTarget, "es", "de");
    CHECK_EQ(deEs.answer, std::string("la madre"));
    CHECK_EQ(deEs.hint, std::string("feminin, regelmäßige Mehrzahl"));
    CHECK_EQ(deEs.answerExample, std::string("Mi madre cocina."));
    CHECK_EQ(deEs.answerLanguage, std::string("es"));
}

void testQuestionContextComesFromTheAskedTerm() {
    const Term es{"verbs_0001", "ser", "unregelmäßig", "Soy profesor.", ""};
    const Term de{"verbs_0001", "sein", "Eigenschaft, Herkunft", "Ich bin Lehrer.", "dauerhaft"};
    CHECK_EQ(studyItemFromTerms(es, de, Direction::NativeToTarget, "es", "de").questionContext, std::string("dauerhaft"));
    CHECK(studyItemFromTerms(es, de, Direction::TargetToNative, "es", "de").questionContext.empty());
}

void testStudyItemFromTermsHidesGapMarks() {
    const Term es{"verbs_0001", "ser", "unregelmäßig", "{Soy} profesor.", ""};
    const Term de{"verbs_0001", "sein", "Eigenschaft, Herkunft", "Ich bin Lehrer.", "dauerhaft"};
    CHECK_EQ(studyItemFromTerms(es, de, Direction::TargetToNative, "es", "de").questionExample, std::string("Soy profesor."));
    CHECK_EQ(studyItemFromTerms(es, de, Direction::NativeToTarget, "es", "de").answerExample, std::string("Soy profesor."));
}

} // namespace

int main() {
    testCustomIdNumber();
    testNextCustomId();
    testFindAndRemoveMyWord();
    testMyWordIdsAndBoxes();
    testSearchMyWords();
    testShufflePositionsKeepsAll();
    testDirectionKey();
    testStudyItemFromMyWordBothDirections();
    testStudyItemFromTermsUsesHintOfAnswerLanguage();
    testQuestionContextComesFromTheAskedTerm();
    testStudyItemFromTermsHidesGapMarks();
    return test_support::summary();
}
