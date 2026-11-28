#ifndef VOCABULARY_TRAINER_ENGINE_CARD_H
#define VOCABULARY_TRAINER_ENGINE_CARD_H

#include <string>

// One flashcard in the card box.
struct Card {
    std::string foreignWord;
    std::string translation;
    std::string hint;
    int box = 1;                 // Leitner box 1-6
    std::string exampleSentence;
};

#endif // VOCABULARY_TRAINER_ENGINE_CARD_H
