#ifndef VOCABULARY_TRAINER_STORAGE_GRAMMARFILES_H
#define VOCABULARY_TRAINER_STORAGE_GRAMMARFILES_H

#include "Engine/Grammar.h"

#include <filesystem>
#include <string>
#include <vector>

// Read-only access to the grammar packs: data/<lang>/<level>/grammar/<NN_rule>/ with
//   pack.tsv       key/value: title, rule, mistake, correction (each once), forms_header and
//                  key_words (optional; word IDs separated by " | ")
//   forms.tsv      label, forms (optional; forms separated by " | ", one per forms_header column)
//   exercises.tsv  id, stage, prompt, cue, choices, answer, translation, explanation, words
//                  (choices and words separated by " | ")
// The loader checks the structure only; tools/validate_data.py checks the content rules. The
// level folder only groups the packs; where a pack appears is computed from its words.

inline const std::string kGrammarFolderName = "grammar";
inline const std::vector<std::string> kGrammarPackHeader = {"key", "value"};
inline const std::vector<std::string> kGrammarFormsHeader = {"label", "forms"};
inline const std::vector<std::string> kGrammarExerciseHeader = {"id",     "stage",       "prompt",
                                                                "cue",    "choices",     "answer",
                                                                "translation", "explanation", "words"};

struct GrammarLoad {
    std::vector<GrammarPack> packs;   // sorted by folder name
    std::vector<std::string> errors;  // invalid packs (they are skipped)
};

// All grammar packs of one level. A missing grammar folder means no packs.
GrammarLoad loadGrammarPacks(const std::filesystem::path& dataRoot, const std::string& language,
                             const std::string& level);

#endif // VOCABULARY_TRAINER_STORAGE_GRAMMARFILES_H
