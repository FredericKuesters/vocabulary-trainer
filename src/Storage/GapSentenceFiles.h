#ifndef VOCABULARY_TRAINER_STORAGE_GAPSENTENCEFILES_H
#define VOCABULARY_TRAINER_STORAGE_GAPSENTENCEFILES_H

#include <filesystem>
#include <map>
#include <string>
#include <vector>

// Extra gap sentences of a chapter: data/<lang>/<level>/gaps/<NN_topic>.tsv (target languages).
// Columns `id`, `sentence`; several rows per ID are allowed. The sentence holds gap marks {…}
// (Engine/GapText.h). The main gap sentence of a word stays its example_sentence.

inline const std::vector<std::string> kGapSentenceHeader = {"id", "sentence"};
inline const std::string kGapFolderName = "gaps";

struct GapSentencesLoad {
    std::map<std::string, std::vector<std::string>> byId;  // in file order per ID
    std::string error;                                     // set if the file exists but is invalid
};

// Reads one extra gap sentence file. A missing file means no extra sentences (no error).
GapSentencesLoad loadGapSentences(const std::filesystem::path& file);

#endif // VOCABULARY_TRAINER_STORAGE_GAPSENTENCEFILES_H
