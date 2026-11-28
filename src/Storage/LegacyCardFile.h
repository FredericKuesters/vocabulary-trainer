#ifndef VOCABULARY_TRAINER_STORAGE_LEGACYCARDFILE_H
#define VOCABULARY_TRAINER_STORAGE_LEGACYCARDFILE_H

#include "Engine/Card.h"

#include <filesystem>
#include <string>
#include <vector>

// File access for the legacy format: foreignWord#translation#hint#box#exampleSentence
// No console output – messages are produced by the presentation layer.

inline const std::string kNoExampleSentence = "No example sentence available.";

// Splits a line from right to left. Lines with only 4 fields get kNoExampleSentence.
// An invalid box becomes box 1.
Card parseLegacyLine(std::string line);

// Builds a line without line break.
std::string formatLegacyLine(const Card& card);

// Replaces the content of `cards` with the file. Empty lines are skipped.
// Returns false (and leaves `cards` unchanged) if the file is missing.
bool loadLegacyFile(const std::string& fileName, std::vector<Card>& cards);

// Overwrites the whole file. Returns false if it cannot be opened.
bool saveLegacyFile(const std::vector<Card>& cards, const std::string& fileName);

// File names of all *.txt files in the folder except CMakeCache.txt (file system order).
std::vector<std::string> findLanguageFiles(const std::filesystem::path& folder);

// Creates an empty file (overwrites an existing one).
bool createEmptyLanguageFile(const std::string& fileName);

#endif // VOCABULARY_TRAINER_STORAGE_LEGACYCARDFILE_H
