#ifndef VOCABULARY_TRAINER_PRESENTATION_LEVELMENU_H
#define VOCABULARY_TRAINER_PRESENTATION_LEVELMENU_H

#include "Presentation/App.h"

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

void runLevelMode(const AppSession& session, std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_LEVELMENU_H
