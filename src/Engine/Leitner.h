#ifndef VOCABULARY_TRAINER_ENGINE_LEITNER_H
#define VOCABULARY_TRAINER_ENGINE_LEITNER_H

#include "Engine/Card.h"

#include <cstddef>
#include <random>
#include <string>
#include <vector>

// Pure learning logic: no console output, no file access.

constexpr int kStartBox = 1;
constexpr int kMaxBox = 6;

// Exact comparison of the input with the translation.
bool isCorrectAnswer(const Card& card, const std::string& input);

// Correct: one box up (at most kMaxBox). Wrong: back to kStartBox.
void applyAnswer(Card& card, bool correct);

// Positions of all cards that are in the given box.
std::vector<std::size_t> indicesInBox(const std::vector<Card>& cards, int box);

// Positions of all cards whose foreign word or translation contains the term.
std::vector<std::size_t> searchCards(const std::vector<Card>& cards, const std::string& term);

// Shuffles the cards into random order.
void shuffleCards(std::vector<Card>& cards, std::mt19937& random);

#endif // VOCABULARY_TRAINER_ENGINE_LEITNER_H
