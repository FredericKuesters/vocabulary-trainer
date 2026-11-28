#include "Presentation/App.h"

#include "Presentation/ConsoleInput.h"
#include "Presentation/MyWordsMenu.h"

#include <algorithm>
#include <cctype>

namespace {

std::string upper(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return std::toupper(c); });
    return text;
}

void showMainMenu(const AppSession& session, std::ostream& out) {
    out << "\n--- Main menu ---\n";
    out << "Language: " << languageDisplayName(session.language)
        << "   Direction: " << directionLabel(session.language, session.direction) << "\n\n";
    out << "1. My Words\n";
    out << "2. Switch direction\n";
    out << "3. Quit\n";
    out << "Your choice: ";
}

void switchDirection(AppSession& session, std::ostream& out) {
    session.direction = session.direction == Direction::ForeignToGerman ? Direction::GermanToForeign
                                                                         : Direction::ForeignToGerman;
    out << "[Info] Direction is now " << directionLabel(session.language, session.direction) << ".\n";
}

} // namespace

std::string languageDisplayName(const std::string& code) {
    if (code == "es") return "Spanish";
    if (code == "de") return "German";
    return code;
}

AnswerLanguage foreignAnswerLanguage(const std::string& code) {
    (void)code;  // only "es" exists so far
    return AnswerLanguage::Spanish;
}

std::string directionLabel(const std::string& language, Direction direction) {
    const std::string foreign = upper(language);
    return direction == Direction::ForeignToGerman ? foreign + " -> DE" : "DE -> " + foreign;
}

void runApp(AppSession& session, std::istream& in, std::ostream& out) {
    while (true) {
        showMainMenu(session, out);
        switch (readMenuNumber(in, out)) {
            case 1: runMyWordsMenu(session, in, out); break;
            case 2: switchDirection(session, out); break;
            case 3:
            case kInputClosed: out << "[Info] Goodbye!\n"; return;
            default: out << "[Error] Invalid choice! Please try again.\n"; break;
        }
    }
}
