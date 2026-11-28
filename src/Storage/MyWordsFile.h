#ifndef VOCABULARY_TRAINER_STORAGE_MYWORDSFILE_H
#define VOCABULARY_TRAINER_STORAGE_MYWORDSFILE_H

#include "Engine/MyWords.h"

#include <filesystem>
#include <string>
#include <vector>

// The user's own words: <root>/user/my_words_<lang>.tsv (gitignored), e.g. for Spanish:
// id, es_word, de_word, hint, es_example, de_example

struct MyWordsLoadResult {
    bool ok = true;  // false: file is invalid and must not be overwritten
    std::vector<MyWord> words;
    std::string error;
};

// Column names for the foreign language `language` (e.g. "es").
std::vector<std::string> myWordsHeader(const std::string& language);

// <root>/user/my_words_<language>.tsv
std::filesystem::path myWordsFilePath(const std::filesystem::path& root, const std::string& language);

// A missing file means "no words yet". IDs must be custom_NNNN and unique; both words must be filled.
MyWordsLoadResult loadMyWordsFile(const std::filesystem::path& path, const std::string& language);

bool saveMyWordsFile(const std::filesystem::path& path, const std::string& language, const std::vector<MyWord>& words);

#endif // VOCABULARY_TRAINER_STORAGE_MYWORDSFILE_H
