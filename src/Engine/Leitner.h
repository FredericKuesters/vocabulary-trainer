#ifndef VOCABULARY_TRAINER_ENGINE_LEITNER_H
#define VOCABULARY_TRAINER_ENGINE_LEITNER_H

#include "Engine/Card.h"

#include <cstddef>
#include <random>
#include <string>
#include <vector>

// Pure learning logic: no console output, no file access.

constexpr int kNewBox = 0;      // never answered correctly yet
constexpr int kRelearnBox = 1;  // where a wrong answer sends a learned word
constexpr int kMaxBox = 6;
constexpr int kStartBox = kRelearnBox;  // legacy cards start here (removed with the legacy UI in M3b)

// Leitner rule for boxes 0-6. Correct: one box up (at most kMaxBox).
// Wrong: back to kRelearnBox, but a word in kNewBox stays there.
// Out-of-range boxes are clamped to 0-6 first.
int nextBox(int box, bool correct);

// Exact comparison of the input with the translation.
bool isCorrectAnswer(const Card& card, const std::string& input);

// Applies nextBox() to the card.
void applyAnswer(Card& card, bool correct);

// Positions of all cards that are in the given box.
std::vector<std::size_t> indicesInBox(const std::vector<Card>& cards, int box);

// Positions of all cards whose foreign word or translation contains the term.
std::vector<std::size_t> searchCards(const std::vector<Card>& cards, const std::string& term);

// Shuffles the cards into random order.
void shuffleCards(std::vector<Card>& cards, std::mt19937& random);

#endif // VOCABULARY_TRAINER_ENGINE_LEITNER_H
