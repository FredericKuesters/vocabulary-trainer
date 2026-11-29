#ifndef VOCABULARY_TRAINER_PRESENTATION_MYWORDSMENU_H
#define VOCABULARY_TRAINER_PRESENTATION_MYWORDSMENU_H

#include "Presentation/App.h"

#include <istream>
#include <ostream>

// The "My Words" area: learn, add, edit and delete the user's own words.
// Always unlocked; not part of the Level Mode chain. If any of its files is invalid, the area
// shows the errors and changes nothing.
void runMyWordsMenu(const AppSession& session, std::istream& in, std::ostream& out);

// One line for the main menu, e.g. "My Words: 3 words, 17 %" (percent of the current direction).
std::string myWordsSummary(const AppSession& session);

#endif // VOCABULARY_TRAINER_PRESENTATION_MYWORDSMENU_H
