#ifndef VOCABULARY_TRAINER_STORAGE_WORDLISTFILES_H
#define VOCABULARY_TRAINER_STORAGE_WORDLISTFILES_H

#include "Engine/StudyItem.h"

#include <array>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

// Read-only access to the master word lists: data/<lang>/<level>/<NN_topic>.tsv
// Level and chapter come from the path; chapters are ordered by file name.

inline const std::vector<std::string> kWordListHeader = {"id", "word", "context", "hint", "example_sentence"};
inline const std::array<std::string, 6> kCefrLevels = {"A1", "A2", "B1", "B2", "C1", "C2"};

struct Chapter {
    std::string level;     // "A1"
    std::string fileName;  // "01_family.tsv"
    std::string topic;     // "family"
    std::vector<Term> terms;
    // Extra gap sentences per ID from gaps/<fileName> (target languages; empty if there is none).
    std::map<std::string, std::vector<std::string>> extraGapSentences;
};

struct LevelLoadResult {
    std::vector<Chapter> chapters;    // only files with at least one word
    std::vector<std::string> errors;  // invalid files (they are skipped)
};

// Topic part of a chapter file name: "01_family.tsv" -> "family". Without "NN_" prefix: the stem.
std::string topicFromFileName(const std::string& fileName);

// CEFR levels that exist as folders under data/<lang>/, in the order A1 ... C2.
std::vector<std::string> availableLevels(const std::filesystem::path& dataRoot, const std::string& language);

// All chapters of one level. Empty files (0 bytes or header only) are not counted as chapters.
// Extra gap sentences are read from gaps/<file name>; an invalid gap file or a row whose ID is not
// in the chapter is reported in `errors` (the chapter itself still loads).
LevelLoadResult loadLevel(const std::filesystem::path& dataRoot, const std::string& language,
                          const std::string& level);

#endif // VOCABULARY_TRAINER_STORAGE_WORDLISTFILES_H
