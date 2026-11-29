#ifndef VOCABULARY_TRAINER_ENGINE_LEITNER_H
#define VOCABULARY_TRAINER_ENGINE_LEITNER_H

// Leitner boxes 0-6. Pure logic, no I/O.

constexpr int kNewBox = 0;      // never answered correctly yet
constexpr int kRelearnBox = 1;  // where a wrong answer sends a learned word
constexpr int kMaxBox = 6;

// Correct: one box up (at most kMaxBox). Wrong: back to kRelearnBox, but a word in kNewBox stays
// there. Out-of-range boxes are clamped to 0-6 first.
int nextBox(int box, bool correct);

#endif // VOCABULARY_TRAINER_ENGINE_LEITNER_H
