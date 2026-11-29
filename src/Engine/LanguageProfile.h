#ifndef VOCABULARY_TRAINER_ENGINE_LANGUAGEPROFILE_H
#define VOCABULARY_TRAINER_ENGINE_LANGUAGEPROFILE_H

#include <map>
#include <string>
#include <utility>
#include <vector>

// Everything the trainer knows about one language. Loaded from data/<code>/language.tsv,
// so no language is wired into the code.

enum class ArticleRule {
    Required,  // the article must be part of the answer
    Optional,  // a leading article in answer or solution is ignored
};

struct LanguageProfile {
    std::string code;                    // folder name, e.g. "es"
    std::string name;                    // display name, e.g. "Spanish"
    std::vector<std::string> articles;   // e.g. "el", "la"
    ArticleRule answerArticle = ArticleRule::Required;
    // "ä" may be written as "ae": both spellings count as correct.
    std::vector<std::pair<std::string, std::string>> spellings;
    // "á" without accent is "a": differing only in these characters is "almost correct".
    std::vector<std::pair<std::string, std::string>> accents;
};

// All loaded profiles by language code.
using LanguageProfiles = std::map<std::string, LanguageProfile>;

#endif // VOCABULARY_TRAINER_ENGINE_LANGUAGEPROFILE_H
