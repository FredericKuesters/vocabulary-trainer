#ifndef VOCABULARY_TRAINER_STORAGE_LEVELCHAINLOADER_H
#define VOCABULARY_TRAINER_STORAGE_LEVELCHAINLOADER_H

#include "Engine/LevelChain.h"

#include <filesystem>
#include <string>
#include <vector>

struct LevelChainLoad {
    LevelChain chain;
    std::vector<std::string> errors;  // invalid word list files (skipped)
};

// Builds the Level Mode chain for a language pair from <dataRoot>/<native>/ and <dataRoot>/<target>/:
// all levels of the native master list in CEFR order, chapters in file order.
LevelChainLoad loadLevelChain(const std::filesystem::path& dataRoot, const std::string& target,
                              const std::string& native);

#endif // VOCABULARY_TRAINER_STORAGE_LEVELCHAINLOADER_H
