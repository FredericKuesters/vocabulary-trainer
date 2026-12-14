#ifndef VOCABULARY_TRAINER_STORAGE_GRAMMARFILES_H
#define VOCABULARY_TRAINER_STORAGE_GRAMMARFILES_H

#include "Engine/Grammar.h"

#include <filesystem>
#include <string>
#include <vector>

// Read-only access to the grammar packs: data/<lang>/<level>/grammar/<NN_rule>/ with
//   pack.tsv       key/value: title, chapter, order, rule, mistake, correction (each once)
//   exercises.tsv  id, stage, prompt, cue, choices, answer (choices separated by " | ")
// The loader checks the structure only; tools/validate_data.py checks the content rules.

inline const std::string kGrammarFolderName = "grammar";
inline const std::vector<std::string> kGrammarPackHeader = {"key", "value"};
inline const std::vector<std::string> kGrammarExerciseHeader = {"id", "stage", "prompt", "cue", "choices", "answer"};

struct GrammarLoad {
    std::vector<GrammarPack> packs;   // sorted by folder name
    std::vector<std::string> errors;  // invalid packs (they are skipped)
};

// All grammar packs of one level. A missing grammar folder means no packs.
GrammarLoad loadGrammarPacks(const std::filesystem::path& dataRoot, const std::string& language,
                             const std::string& level);

#endif // VOCABULARY_TRAINER_STORAGE_GRAMMARFILES_H
