// Tests for the Leitner logic in src/Engine/Leitner.*
#include "Engine/Leitner.h"
#include "test_support.h"

#include <algorithm>

namespace {

Card card(const std::string& word, const std::string& translation, int box = 1) {
    Card v;
    v.foreignWord = word;
    v.translation = translation;
    v.box = box;
    return v;
}

void testCorrectAnswerMovesUpOneBox() {
    Card v = card("casa", "Haus", 1);
    applyAnswer(v, true);
    CHECK_EQ(v.box, 2);
    v.box = 5;
    applyAnswer(v, true);
    CHECK_EQ(v.box, 6);
}

void testBox6StaysOnCorrectAnswer() {
    Card v = card("casa", "Haus", kMaxBox);
    applyAnswer(v, true);
    CHECK_EQ(v.box, kMaxBox);
}

void testWrongAnswerResetsToBox1() {
    Card v = card("casa", "Haus", 4);
    applyAnswer(v, false);
    CHECK_EQ(v.box, kStartBox);
    applyAnswer(v, false);
    CHECK_EQ(v.box, kStartBox);
}

void testNextBoxRules() {
    CHECK_EQ(nextBox(0, true), 1);
    CHECK_EQ(nextBox(0, false), 0);   // new word stays new
    CHECK_EQ(nextBox(1, false), 1);
    CHECK_EQ(nextBox(5, false), 1);
    CHECK_EQ(nextBox(5, true), 6);
    CHECK_EQ(nextBox(6, true), 6);    // upper limit
    CHECK_EQ(nextBox(6, false), 1);
    CHECK_EQ(nextBox(-3, true), 1);   // clamped to 0 first
    CHECK_EQ(nextBox(-3, false), 0);
    CHECK_EQ(nextBox(9, true), 6);    // clamped to 6 first
    CHECK_EQ(nextBox(9, false), 1);
}

void testWrongAnswerInBox0StaysInBox0() {
    Card v = card("casa", "Haus", 0);
    applyAnswer(v, false);
    CHECK_EQ(v.box, kNewBox);
    applyAnswer(v, true);
    CHECK_EQ(v.box, 1);
}

void testAnswerComparisonIsExact() {
    const Card v = card("casa", "Haus");
    CHECK(isCorrectAnswer(v, "Haus"));
    CHECK(!isCorrectAnswer(v, "haus"));   // current behaviour: case-sensitive
    CHECK(!isCorrectAnswer(v, "Haus "));  // current behaviour: no trimming
    CHECK(!isCorrectAnswer(v, ""));
}

void testIndicesInBox() {
    const std::vector<Card> empty;
    CHECK(indicesInBox(empty, 1).empty());

    const std::vector<Card> cards = {card("a", "A", 1), card("b", "B", 2), card("c", "C", 1)};
    CHECK(indicesInBox(cards, 1) == std::vector<std::size_t>({0, 2}));
    CHECK(indicesInBox(cards, 2) == std::vector<std::size_t>({1}));
    CHECK(indicesInBox(cards, 6).empty());
    CHECK(indicesInBox(cards, 0).empty());
}

void testSearchInForeignWordAndTranslation() {
    const std::vector<Card> cards = {card("casa", "Haus"), card("perro", "Hund"), card("casita", "Häuschen")};
    CHECK(searchCards(cards, "cas") == std::vector<std::size_t>({0, 2}));
    CHECK(searchCards(cards, "Hund") == std::vector<std::size_t>({1}));
    CHECK(searchCards(cards, "gato").empty());
    CHECK_EQ(searchCards(cards, "").size(), 3u);  // empty term matches everything
    CHECK(searchCards({}, "casa").empty());
}

void testShuffleKeepsAllCards() {
    std::vector<Card> cards;
    for (int i = 0; i < 20; ++i) cards.push_back(card("w" + std::to_string(i), "t"));
    std::mt19937 random(42);
    shuffleCards(cards, random);

    CHECK_EQ(cards.size(), 20u);
    std::vector<std::string> words;
    for (const auto& v : cards) words.push_back(v.foreignWord);
    std::sort(words.begin(), words.end());
    CHECK(std::adjacent_find(words.begin(), words.end()) == words.end());  // no duplicates, none lost

    std::vector<Card> empty;
    shuffleCards(empty, random);
    CHECK(empty.empty());
}

} // namespace

int main() {
    testCorrectAnswerMovesUpOneBox();
    testBox6StaysOnCorrectAnswer();
    testWrongAnswerResetsToBox1();
    testNextBoxRules();
    testWrongAnswerInBox0StaysInBox0();
    testAnswerComparisonIsExact();
    testIndicesInBox();
    testSearchInForeignWordAndTranslation();
    testShuffleKeepsAllCards();
    return test_support::summary();
}
