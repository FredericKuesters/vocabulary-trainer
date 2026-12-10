#ifndef VOCABULARY_TRAINER_PRESENTATION_MYWORDSMENU_H
#define VOCABULARY_TRAINER_PRESENTATION_MYWORDSMENU_H

#include "Presentation/App.h"
#include "Presentation/Navigation.h"

#include <istream>
#include <ostream>

// The "My Words" area: learn, add, edit and delete the user's own words.
// Always unlocked; not part of the Level Mode chain. If any of its files is invalid, the area
// shows the errors and changes nothing.
// Returns Jump::None when the user goes back with 0, otherwise the jump the caller has to handle.
// Every change is saved right away, so nothing is lost by a jump.
Jump runMyWordsMenu(const AppSession& session, std::istream& in, std::ostream& out);

// One line for the main menu, e.g. "My Words: 3 words, 17 %" (percent of the current direction).
std::string myWordsSummary(const AppSession& session);

#endif // VOCABULARY_TRAINER_PRESENTATION_MYWORDSMENU_H
