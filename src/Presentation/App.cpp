#include "Presentation/App.h"

#include "Presentation/ConsoleInput.h"
#include "Presentation/LevelMenu.h"
#include "Presentation/MyWordsMenu.h"
#include "Presentation/Navigation.h"
#include "Storage/LanguageProfileFile.h"

#include <algorithm>
#include <cctype>

namespace {

std::string upper(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return std::toupper(c); });
    return text;
}

void showMainMenu(const AppSession& session, std::ostream& out) {
    out << "\n--- Main menu ---\n";
    out << "Language: " << session.target().name << " (" << upper(session.targetLanguage) << ")"
        << "   Direction: " << directionLabel(session, session.direction) << "\n";
    out << levelModeSummary(session) << "   |   " << myWordsSummary(session) << "\n\n";
    out << "1. Level Mode\n";
    out << "2. My Words\n";
    out << "3. Switch direction\n";
    out << "4. Switch language\n";
    out << "5. Quit\n";
    out << jumpBar() << "\n";
    out << "Your choice: ";
}

void switchDirection(AppSession& session, std::ostream& out) {
    session.direction = session.direction == Direction::TargetToNative ? Direction::NativeToTarget
                                                                       : Direction::TargetToNative;
    out << "[Info] Direction is now " << directionLabel(session, session.direction) << ".\n";
}

void showTargetLanguages(const AppSession& session, std::ostream& out) {
    out << "\n--- Languages ---\n";
    for (std::size_t i = 0; i < session.targets.size(); ++i) {
        const std::string& code = session.targets[i];
        out << i + 1 << ". " << session.profiles.at(code).name << " (" << code << ")"
            << (code == session.targetLanguage ? "  <- current" : "") << "\n";
    }
    out << jumpBar() << "\nChoose a language (0 to cancel): ";
}

// Returns Jump::None when done or cancelled, otherwise the jump the user typed.
Jump switchLanguage(AppSession& session, std::istream& in, std::ostream& out) {
    if (session.targets.size() == 1) {
        out << "[Info] Only one target language is available (" << session.target().name << ").\n";
        return Jump::None;
    }
    showTargetLanguages(session, out);
    const MenuChoice choice = readMenuChoice(in, out);
    if (choice.jump != Jump::None || choice.number == 0) return choice.jump;
    const std::size_t number = static_cast<std::size_t>(choice.number);
    if (number > session.targets.size()) {
        out << "[Error] Invalid choice!\n";
        return Jump::None;
    }
    session.targetLanguage = session.targets[number - 1];
    out << "[Info] Language is now " << session.target().name << ".\n";
    return Jump::None;
}

} // namespace

SessionStart startSession(const std::filesystem::path& root, const std::string& nativeLanguage) {
    SessionStart start;
    const std::filesystem::path dataRoot = root / "data";
    const ProfileLoadResult native = loadLanguageProfile(dataRoot, nativeLanguage);
    if (!native.ok) {
        start.errors.push_back("Native language profile cannot be loaded: " + native.error);
        return start;
    }
    TargetLanguagesLoad targets = loadTargetLanguages(dataRoot, nativeLanguage);
    start.warnings = targets.errors;
    if (targets.profiles.empty()) {
        start.errors.push_back("No target language found. Expected " + (dataRoot / "<code>" / "language.tsv").string());
        return start;
    }

    AppSession& session = start.session;
    session.root = root;
    session.nativeLanguage = nativeLanguage;
    session.profiles.emplace(nativeLanguage, native.profile);
    for (LanguageProfile& profile : targets.profiles) {
        session.targets.push_back(profile.code);
        session.profiles.emplace(profile.code, std::move(profile));
    }
    session.targetLanguage = session.targets.front();
    start.ok = true;
    return start;
}

std::string directionLabel(const AppSession& session, Direction direction) {
    const std::string target = upper(session.targetLanguage);
    const std::string native = upper(session.nativeLanguage);
    return direction == Direction::TargetToNative ? target + " -> " + native : native + " -> " + target;
}

namespace {

// Runs one main menu choice and returns the jump that follows from it.
Jump runMainChoice(AppSession& session, int choice, std::istream& in, std::ostream& out) {
    switch (choice) {
        case 1: return runLevelMode(session, Jump::None, in, out);
        case 2: return runMyWordsMenu(session, in, out);
        case 3: switchDirection(session, out); return Jump::None;
        case 4: return switchLanguage(session, in, out);
        case 5: return Jump::Quit;
        default: out << "[Error] Invalid choice! Please try again.\n"; return Jump::None;
    }
}

} // namespace

void runApp(AppSession& session, std::istream& in, std::ostream& out) {
    Jump pending = Jump::None;
    while (true) {
        if (pending == Jump::Quit) {
            out << "[Info] Goodbye!\n";
            return;
        }
        if (pending == Jump::Level || pending == Jump::Chapter) {
            pending = runLevelMode(session, pending, in, out);
            continue;
        }
        showMainMenu(session, out);
        const MenuChoice choice = readMenuChoice(in, out);
        pending = choice.jump == Jump::None ? runMainChoice(session, choice.number, in, out) : choice.jump;
    }
}
