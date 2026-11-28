#include "Presentation/App.h"

#include "Presentation/ConsoleInput.h"
#include "Presentation/MyWordsMenu.h"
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
        << "   Direction: " << directionLabel(session, session.direction) << "\n\n";
    out << "1. My Words\n";
    out << "2. Switch direction\n";
    out << "3. Quit\n";
    out << "Your choice: ";
}

void switchDirection(AppSession& session, std::ostream& out) {
    session.direction = session.direction == Direction::TargetToNative ? Direction::NativeToTarget
                                                                       : Direction::TargetToNative;
    out << "[Info] Direction is now " << directionLabel(session, session.direction) << ".\n";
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
