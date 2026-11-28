#include "Engine/Leitner.h"

#include <algorithm>

bool isCorrectAnswer(const Card& card, const std::string& input) {
    return input == card.translation;
}

void applyAnswer(Card& card, bool correct) {
    if (!correct) {
        card.box = kStartBox;
        return;
    }
    if (card.box < kMaxBox) {
        ++card.box;
    }
}

std::vector<std::size_t> indicesInBox(const std::vector<Card>& cards, int box) {
    std::vector<std::size_t> indices;
    for (std::size_t i = 0; i < cards.size(); ++i) {
        if (cards[i].box == box) {
            indices.push_back(i);
        }
    }
    return indices;
}

std::vector<std::size_t> searchCards(const std::vector<Card>& cards, const std::string& term) {
    std::vector<std::size_t> hits;
    for (std::size_t i = 0; i < cards.size(); ++i) {
        const bool inForeignWord = cards[i].foreignWord.find(term) != std::string::npos;
        const bool inTranslation = cards[i].translation.find(term) != std::string::npos;
        if (inForeignWord || inTranslation) {
            hits.push_back(i);
        }
    }
    return hits;
}

void shuffleCards(std::vector<Card>& cards, std::mt19937& random) {
    std::shuffle(cards.begin(), cards.end(), random);
}
