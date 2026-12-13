#ifndef VOCABULARY_TRAINER_ENGINE_LEVELNAVIGATION_H
#define VOCABULARY_TRAINER_ENGINE_LEVELNAVIGATION_H

#include "Engine/LevelChain.h"
#include "Engine/LevelProgress.h"

#include <cstddef>
#include <optional>
#include <string>

// Where the menu jumps "go to level" and "go to chapter" lead in Level Mode. Pure logic, no I/O.
// `unlocked` is the number of unlocked chapters (chapters 1..unlocked are free).

// Chapter a "go to chapter" jump opens: the remembered chapter if it is in the chain and
// unlocked, otherwise the highest unlocked chapter. Returns 0 only for an empty chain.
std::size_t jumpChapter(const LevelChain& chain, std::size_t unlocked, const std::optional<ChapterRef>& remembered);

// Level a "go to level" jump opens: the remembered level if it is unlocked, otherwise the level
// of the highest unlocked chapter. Returns "" only for an empty chain.
std::string jumpLevel(const LevelChain& chain, std::size_t unlocked, const std::string& remembered);

#endif // VOCABULARY_TRAINER_ENGINE_LEVELNAVIGATION_H
