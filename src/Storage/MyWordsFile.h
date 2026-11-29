#ifndef VOCABULARY_TRAINER_STORAGE_MYWORDSFILE_H
#define VOCABULARY_TRAINER_STORAGE_MYWORDSFILE_H

#include "Engine/MyWords.h"

#include <filesystem>
#include <string>
#include <vector>

// The user's own words per language pair: <root>/user/my_words_<target>_<native>.tsv (gitignored),
// e.g. my_words_es_de.tsv with columns id, es_word, de_word, hint, es_example, de_example.

struct MyWordsLoadResult {
    bool ok = true;  // false: file is invalid and must not be overwritten
    std::vector<MyWord> words;
    std::string error;
};

// Column names for a language pair.
std::vector<std::string> myWordsHeader(const std::string& target, const std::string& native);

// <root>/user/my_words_<target>_<native>.tsv
std::filesystem::path myWordsFilePath(const std::filesystem::path& root, const std::string& target,
                                      const std::string& native);

// A missing file means "no words yet". IDs must be custom_NNNN and unique; both words must be filled.
MyWordsLoadResult loadMyWordsFile(const std::filesystem::path& path, const std::string& target,
                                  const std::string& native);

bool saveMyWordsFile(const std::filesystem::path& path, const std::string& target, const std::string& native,
                     const std::vector<MyWord>& words);

#endif // VOCABULARY_TRAINER_STORAGE_MYWORDSFILE_H
