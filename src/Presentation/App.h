#ifndef VOCABULARY_TRAINER_PRESENTATION_APP_H
#define VOCABULARY_TRAINER_PRESENTATION_APP_H

#include "Engine/StudyItem.h"

#include <filesystem>
#include <istream>
#include <ostream>
#include <string>

// The console application. Works on any stream so whole sessions can be tested.

struct AppSession {
    std::filesystem::path root;               // folder that holds data/, user/ and progress/
    std::string language = "es";              // foreign language code
    Direction direction = Direction::ForeignToGerman;
};

// "Spanish" for "es"; unknown codes are returned unchanged.
std::string languageDisplayName(const std::string& code);

// Answer rules for answers in the foreign language (currently only Spanish is supported).
AnswerLanguage foreignAnswerLanguage(const std::string& code);

// "ES -> DE" / "DE -> ES"
std::string directionLabel(const std::string& language, Direction direction);

// Runs the main menu until the user quits or the input ends.
void runApp(AppSession& session, std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_APP_H
