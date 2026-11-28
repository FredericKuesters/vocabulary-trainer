#ifndef VOCABULARY_TRAINER_ENGINE_LEVELROUND_H
#define VOCABULARY_TRAINER_ENGINE_LEVELROUND_H

#include "Engine/LevelProgress.h"

#include <cstddef>
#include <random>
#include <string>
#include <vector>

// Choosing the words of a Level Mode round and describing new unlocks. Pure logic, no I/O.

// Number of words in one "Learn a round". Change it here only.
inline constexpr std::size_t kRoundSize = 17;

// Up to `size` word positions of the chapter: lowest boxes first, random order within a box.
std::vector<std::size_t> roundPositions(const LevelChapter& chapter, const ProgressMap& progress, std::size_t size,
                                        std::mt19937& random);

// All word positions of the chapter in `box`, in random order.
std::vector<std::size_t> boxPositions(const LevelChapter& chapter, const ProgressMap& progress, int box,
                                      std::mt19937& random);

// Number of words per box 0-6 in the chapter.
std::vector<std::size_t> boxCounts(const LevelChapter& chapter, const ProgressMap& progress);

// Chapters and levels that became unlocked when the unlocked count grew from `before` to `after`.
struct UnlockNews {
    std::vector<std::size_t> chapters;  // 1-based chain positions
    std::vector<std::string> levels;    // levels whose first chapter is among them
};
UnlockNews unlockNews(const LevelChain& chain, std::size_t before, std::size_t after);

// Levels of the chain in chain order (each once).
std::vector<std::string> chainLevels(const LevelChain& chain);

// Chain positions (1-based) of the chapters of one level.
std::vector<std::size_t> levelPositions(const LevelChain& chain, const std::string& level);

#endif // VOCABULARY_TRAINER_ENGINE_LEVELROUND_H
