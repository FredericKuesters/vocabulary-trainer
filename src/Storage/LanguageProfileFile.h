#ifndef VOCABULARY_TRAINER_STORAGE_LANGUAGEPROFILEFILE_H
#define VOCABULARY_TRAINER_STORAGE_LANGUAGEPROFILEFILE_H

#include "Engine/LanguageProfile.h"

#include <filesystem>
#include <string>
#include <vector>

// Language profiles: data/<code>/language.tsv with columns key, value.
//   name            display name (exactly once)
//   article         one article per line (no spaces)
//   answer_article  required | optional (exactly once)
//   spelling        x=y: character x may be written as y (y: one or more characters)
//   accent          x=y: character x without its accent is character y

inline const std::vector<std::string> kLanguageProfileHeader = {"key", "value"};

struct ProfileLoadResult {
    bool ok = false;
    LanguageProfile profile;
    std::string error;
};

std::filesystem::path languageProfilePath(const std::filesystem::path& dataRoot, const std::string& code);

ProfileLoadResult loadLanguageProfile(const std::filesystem::path& dataRoot, const std::string& code);

struct TargetLanguagesLoad {
    std::vector<LanguageProfile> profiles;  // valid target languages, sorted by code
    std::vector<std::string> errors;        // invalid profiles (those languages are not offered)
};

// Every folder data/<code>/ with a language.tsv except the native language.
TargetLanguagesLoad loadTargetLanguages(const std::filesystem::path& dataRoot, const std::string& nativeCode);

#endif // VOCABULARY_TRAINER_STORAGE_LANGUAGEPROFILEFILE_H
