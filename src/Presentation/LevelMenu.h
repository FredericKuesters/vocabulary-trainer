#ifndef VOCABULARY_TRAINER_PRESENTATION_LEVELMENU_H
#define VOCABULARY_TRAINER_PRESENTATION_LEVELMENU_H

#include "Presentation/App.h"
#include "Presentation/Navigation.h"

#include <istream>
#include <optional>
#include <ostream>
#include <string>

// Level Mode: levels -> chapters -> learn a round or one box. The word lists in data/ are
// read-only here; only progress/ is written.

// "basic_verbs" -> "Basic verbs"
std::string topicDisplayName(const std::string& topic);

// One line for the main menu, e.g. "Level Mode: 12 % (A1 18 %)".
std::string levelModeSummary(const AppSession& session);

// Runs Level Mode. `entry` opens it directly at the level (Jump::Level) or chapter (Jump::Chapter)
// jump target; Jump::None starts at the level list. Returns Jump::None when the user goes back
// with 0, otherwise the jump the caller has to handle (Jump::MainMenu or Jump::Quit).
Jump runLevelMode(AppSession& session, Jump entry, std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_LEVELMENU_H
