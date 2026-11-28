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
    std::string language;          // foreign language code, e.g. "es"
    std::vector<MyWord> words;
    ProgressMap foreignToGerman;   // progress/es_de.tsv
    ProgressMap germanToForeign;   // progress/de_es.tsv

    ProgressMap& progressFor(Direction direction);
    const ProgressMap& progressFor(Direction direction) const;
};

struct MyWordsLoad {
    bool ok = true;                   // false: at least one file is invalid; nothing may be saved
    MyWordsData data;
    std::vector<std::string> errors;
};

MyWordsLoad loadMyWordsData(const std::filesystem::path& root, const std::string& language);

bool saveMyWordsList(const std::filesystem::path& root, const MyWordsData& data);
bool saveMyWordsProgress(const std::filesystem::path& root, const MyWordsData& data, Direction direction);

#endif // VOCABULARY_TRAINER_STORAGE_MYWORDSSTORE_H
