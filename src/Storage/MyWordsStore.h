#ifndef VOCABULARY_TRAINER_STORAGE_MYWORDSSTORE_H
#define VOCABULARY_TRAINER_STORAGE_MYWORDSSTORE_H

#include "Engine/MyWords.h"
#include "Engine/Progress.h"
#include "Engine/StudyItem.h"

#include <filesystem>
#include <string>
#include <vector>

// Everything My Words needs, loaded together: the word list and the progress of both directions.
// The progress files are shared with Level Mode; entries of other IDs are kept when saving.

struct MyWordsData {
    std::string targetLanguage;    // e.g. "es"
    std::string nativeLanguage;    // e.g. "de"
    std::vector<MyWord> words;
    ProgressMap targetToNative;    // progress/<target>_<native>.tsv
    ProgressMap nativeToTarget;    // progress/<native>_<target>.tsv

    ProgressMap& progressFor(Direction direction);
    const ProgressMap& progressFor(Direction direction) const;
};

struct MyWordsLoad {
    bool ok = true;                   // false: at least one file is invalid; nothing may be saved
    MyWordsData data;
    std::vector<std::string> errors;
};

MyWordsLoad loadMyWordsData(const std::filesystem::path& root, const std::string& target, const std::string& native);

bool saveMyWordsList(const std::filesystem::path& root, const MyWordsData& data);
bool saveMyWordsProgress(const std::filesystem::path& root, const MyWordsData& data, Direction direction);

#endif // VOCABULARY_TRAINER_STORAGE_MYWORDSSTORE_H
