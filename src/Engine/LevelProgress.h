#ifndef VOCABULARY_TRAINER_ENGINE_LEVELPROGRESS_H
#define VOCABULARY_TRAINER_ENGINE_LEVELPROGRESS_H

#include "Engine/LevelChain.h"
#include "Engine/Progress.h"

#include <cstddef>
#include <optional>
#include <string>

// Unlocking and percentages in Level Mode, always for one direction (one ProgressMap).
// Pure logic, no I/O.

// Identifies a chapter independent of its number: level + topic (unique per level).
struct ChapterRef {
    std::string level;
    std::string topic;
    bool operator==(const ChapterRef& other) const { return level == other.level && topic == other.topic; }
};

// Lowest box of all words in the chapter (kNewBox for words without progress).
int lowestBox(const LevelChapter& chapter, const ProgressMap& progress);

// Number of unlocked chapters along the chain (chapters 1..n are unlocked).
// Start: max(1, storedCount). Then repeatedly n = max over unlocked chapters k of (k + lowest box
// in k), limited to the chain length, until nothing changes. Never smaller than storedCount
// (once unlocked, always unlocked). Returns 0 for an empty chain.
std::size_t unlockedChapterCount(const LevelChain& chain, const ProgressMap& progress, std::size_t storedCount);

// Position (1-based) of a chapter in the chain, or nothing if it does not exist.
std::optional<std::size_t> chapterPosition(const LevelChain& chain, const ChapterRef& ref);

// Chapter at a 1-based position (position must be 1..chain.size()).
ChapterRef chapterRefAt(const LevelChain& chain, std::size_t position);

// Percentages (sum of boxes / (words * 6)) for one chapter, one level and the whole language.
double chapterPercent(const LevelChapter& chapter, const ProgressMap& progress);
double levelPercent(const LevelChain& chain, const std::string& level, const ProgressMap& progress);
double languagePercent(const LevelChain& chain, const ProgressMap& progress);

#endif // VOCABULARY_TRAINER_ENGINE_LEVELPROGRESS_H
