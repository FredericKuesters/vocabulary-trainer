#ifndef VOCABULARY_TRAINER_STORAGE_UNLOCKFILE_H
#define VOCABULARY_TRAINER_STORAGE_UNLOCKFILE_H

#include "Engine/LevelProgress.h"

#include <filesystem>
#include <optional>
#include <string>

// Highest unlocked Level Mode chapter per direction: <root>/progress/<from>_<to>_unlock.tsv
// key   value
// level A1
// topic time

inline const std::vector<std::string> kUnlockHeader = {"key", "value"};

struct UnlockLoadResult {
    bool ok = true;                   // false: invalid file, must not be overwritten
    std::optional<ChapterRef> chapter;  // nothing if the file does not exist yet
    std::string error;
};

std::filesystem::path unlockFilePath(const std::filesystem::path& root, const std::string& directionKey);

// level must be a CEFR level (A1 ... C2), topic lower case letters, digits and underscores.
UnlockLoadResult loadUnlockFile(const std::filesystem::path& path);

bool saveUnlockFile(const std::filesystem::path& path, const ChapterRef& chapter);

#endif // VOCABULARY_TRAINER_STORAGE_UNLOCKFILE_H
