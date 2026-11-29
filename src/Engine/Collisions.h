#ifndef VOCABULARY_TRAINER_ENGINE_COLLISIONS_H
#define VOCABULARY_TRAINER_ENGINE_COLLISIONS_H

#include "Engine/LanguageProfile.h"
#include "Engine/StudyItem.h"

#include <vector>

// Collisions: different cards whose question looks the same (e.g. "el tiempo" for das Wetter and
// die Zeit). Then every answer of these cards counts as correct. Pure logic, no I/O.

// True if both items ask the same: their question alternatives overlap after the comparison
// rules of `questionLanguage`, and their contexts are equal.
bool sameQuestion(const StudyItem& a, const StudyItem& b, const LanguageProfile& questionLanguage);

// Fills `otherAnswers` of every asked item with the answers of all other items in `pool` that
// ask the same question. Answers equal to the item's own answer are left out.
void attachCollidingAnswers(std::vector<StudyItem>& asked, const std::vector<StudyItem>& pool,
                            const LanguageProfile& questionLanguage);

#endif // VOCABULARY_TRAINER_ENGINE_COLLISIONS_H
