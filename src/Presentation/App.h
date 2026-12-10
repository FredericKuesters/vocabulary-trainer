#ifndef VOCABULARY_TRAINER_PRESENTATION_APP_H
#define VOCABULARY_TRAINER_PRESENTATION_APP_H

#include "Engine/LanguageProfile.h"
#include "Engine/LevelProgress.h"
#include "Engine/StudyItem.h"

#include <filesystem>
#include <optional>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

// The console application. Works on any stream so whole sessions can be tested.

// The master word lists are written in this language (for now always German).
inline const std::string kDefaultNativeLanguage = "de";

struct AppSession {
    std::filesystem::path root;        // folder that holds data/, user/ and progress/
    std::string nativeLanguage;        // language code, e.g. "de"
    std::string targetLanguage;        // language code, e.g. "es"
    std::vector<std::string> targets;  // all available target language codes, sorted
    Direction direction = Direction::TargetToNative;
    LanguageProfiles profiles;         // native + all valid target profiles
    // Last level and chapter opened in Level Mode; targets of the jumps l and c. Only kept in
    // memory; if they are locked or missing, the highest unlocked level/chapter is used.
    std::string lastLevel;
    std::optional<ChapterRef> lastChapter;

    const LanguageProfile& native() const { return profiles.at(nativeLanguage); }
    const LanguageProfile& target() const { return profiles.at(targetLanguage); }
};

struct SessionStart {
    bool ok = false;                   // false: the program cannot run (see errors)
    AppSession session;
    std::vector<std::string> errors;   // fatal problems
    std::vector<std::string> warnings; // e.g. invalid target profiles that are not offered
};

// Loads the native profile and all target languages from <root>/data. The first target
// language (by code) is selected.
SessionStart startSession(const std::filesystem::path& root, const std::string& nativeLanguage = kDefaultNativeLanguage);

// "ES -> DE" / "DE -> ES" for the selected languages and direction.
std::string directionLabel(const AppSession& session, Direction direction);

// Runs the main menu until the user quits or the input ends.
void runApp(AppSession& session, std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_APP_H
