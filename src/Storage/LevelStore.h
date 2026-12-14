#ifndef VOCABULARY_TRAINER_STORAGE_LEVELSTORE_H
#define VOCABULARY_TRAINER_STORAGE_LEVELSTORE_H

#include "Engine/LevelChain.h"
#include "Engine/Progress.h"
#include "Engine/StudyItem.h"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

// Everything Level Mode needs for one direction: the chain (read-only from data/), the progress
// and the number of unlocked chapters. Only progress/ is ever written.

struct LevelData {
    std::string targetLanguage;
    std::string nativeLanguage;
    Direction direction = Direction::TargetToNative;
    LevelChain chain;
    ProgressMap progress;
    std::size_t unlocked = 0;   // chapters 1..unlocked are free
    ProgressMap gapProgress;    // gap text boxes of the target language (both directions share them)
};

struct LevelLoad {
    bool ok = true;                     // false: a progress file is invalid; nothing may be saved
    LevelData data;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;  // skipped word list files, unknown stored chapter
};

// Loads the chain, the progress, the gap progress (progress/<target>_gap.tsv) and the unlock file of the direction and recomputes the unlocked
// chapters. If the result is higher than the stored value, the unlock file is updated at once,
// so an unlocked chapter stays unlocked even if boxes drop later.
LevelLoad loadLevelData(const std::filesystem::path& root, const std::string& target, const std::string& native,
                        Direction direction);

bool saveLevelProgress(const std::filesystem::path& root, const LevelData& data);
bool saveLevelUnlock(const std::filesystem::path& root, const LevelData& data);
bool saveGapProgress(const std::filesystem::path& root, const LevelData& data);

#endif // VOCABULARY_TRAINER_STORAGE_LEVELSTORE_H
