#ifndef VOCABULARY_TRAINER_STORAGE_PROGRESSFILE_H
#define VOCABULARY_TRAINER_STORAGE_PROGRESSFILE_H

#include "Engine/Progress.h"

#include <filesystem>
#include <string>

// Learning progress per direction: <root>/progress/<key>.tsv with columns id, box (gitignored).

inline const std::vector<std::string> kProgressHeader = {"id", "box"};

struct ProgressLoadResult {
    bool ok = true;       // false: file is invalid and must not be overwritten
    ProgressMap progress;
    std::string error;
};

// <root>/progress/<directionKey>.tsv, e.g. progress/es_de.tsv
std::filesystem::path progressFilePath(const std::filesystem::path& root, const std::string& directionKey);

// A missing file means "no progress yet". Boxes must be whole numbers 0-6, IDs unique and non-empty.
ProgressLoadResult loadProgressFile(const std::filesystem::path& path);

// Writes all entries sorted by ID.
bool saveProgressFile(const std::filesystem::path& path, const ProgressMap& progress);

#endif // VOCABULARY_TRAINER_STORAGE_PROGRESSFILE_H
