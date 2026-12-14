#include "Presentation/GrammarMenu.h"

#include "Engine/GapText.h"
#include "Engine/GrammarQuiz.h"
#include "Presentation/GrammarQuizDialog.h"

#include <algorithm>
#include <cmath>

namespace {

struct Context {
    AppSession& session;
    LevelData& data;
    std::mt19937& random;
    std::istream& in;
    std::ostream& out;
};

long percent(double value) {
    return std::lround(value);
}

std::string keyOf(const GrammarPack& pack) {
    return pack.level + "/" + pack.folder;
}

double learnedShare(const LevelData& data, const GrammarPack& pack) {
    return learnedWordShare(pack, data.progress, data.otherProgress);
}

bool unlocked(const LevelData& data, const WordPositions& positions, const GrammarPack& pack) {
    const std::optional<std::size_t> home = packHomePosition(pack, positions);
    const bool homeUnlocked = home && *home <= data.unlocked;
    return isPackUnlocked(pack, homeUnlocked, learnedShare(data, pack),
                          keyWordsLearned(pack, data.progress, data.otherProgress), data.grammarProgress);
}

void readPack(const GrammarPack& pack, std::ostream& out) {
    out << "\n=== " << pack.title << " ===\n" << pack.rule << "\n";
    if (!pack.forms.empty()) {
        out << "\nForms:\n";
        showFormsTable(pack, out);
    }
    out << "\nExamples:\n";
    for (const GrammarExercise& exercise : pack.exercises) {
        if (exercise.stage != GrammarStage::Example) continue;
        out << "  " << filledText(exerciseGaps(exercise)) << "  -  " << exercise.translation << "\n";
    }
    out << "\nTypical mistake:\n  Wrong: " << pack.mistake << "\n  Right: " << pack.correction << "\n";
}

// Plays one round and saves it. Returns the quiz shortcut the user typed, if any.
Jump practise(Context& c, const GrammarPack& pack) {
    const std::vector<GrammarTask> round = grammarRound(pack, c.data.grammarProgress, c.random);
    const long before = percent(packPercent(pack, c.data.grammarProgress));
    const StudySummary summary = runGrammarQuiz(round, pack, c.data.grammarProgress, c.session.target(), c.in, c.out);
    if (summary.cancelled) c.out << "\n[Info] Round cancelled (input ended). The current exercise was not graded.\n";
    if (summary.jump != Jump::None) c.out << "\n[Info] Round stopped. The current exercise was not graded.\n";
    c.out << "\n--- Grammar round finished ---\n";
    c.out << "You solved " << summary.correct << " of " << summary.answered << " exercises";
    if (summary.almost > 0) c.out << " (" << summary.almost << " almost - check the accents)";
    c.out << ".\n" << pack.title << ": " << before << " % -> " << percent(packPercent(pack, c.data.grammarProgress))
          << " %\n";
    if (summary.answered > 0 && !saveGrammarProgress(c.session.root, c.data)) {
        c.out << "[Error] Could not save the grammar progress.\n";
    }
    return summary.jump;
}

// Menu of one pack. Returns Jump::None for "back" (0); other jumps go to the caller.
Jump runPack(Context& c, const GrammarPack& pack) {
    readPack(pack, c.out);  // the rule comes first when a pack is opened
    while (true) {
        c.out << "\n--- " << pack.title << " --- " << percent(packPercent(pack, c.data.grammarProgress)) << " %\n";
        c.out << "1. Read the rule again\n2. Practise (up to " << kGrammarRoundSize << " exercises)\n0. Back\n"
              << jumpBar() << "\nYour choice: ";
        const MenuChoice choice = readMenuChoice(c.in, c.out);
        if (choice.jump != Jump::None) return choice.jump;
        if (choice.number == 0) return Jump::None;
        if (choice.number == 1) {
            readPack(pack, c.out);
        } else if (choice.number == 2) {
            if (const Jump jump = practise(c, pack); jump != Jump::None) return jump;  // already saved
        } else {
            c.out << "[Error] Invalid choice! Please try again.\n";
        }
    }
}

// "12 of 20 words learned, 16 needed"
std::string lockText(const LevelData& data, const GrammarPack& pack) {
    const std::size_t words = packWords(pack).size();
    const auto learned = static_cast<std::size_t>(std::lround(learnedShare(data, pack) * static_cast<double>(words)));
    const auto needed = static_cast<std::size_t>(std::ceil(kGrammarWordShare * static_cast<double>(words) - 1e-9));
    std::string text = std::to_string(learned) + " of " + std::to_string(words) + " words learned, " +
                       std::to_string(needed) + " needed";
    if (!keyWordsLearned(pack, data.progress, data.otherProgress)) text += ", key words not learned yet";
    return text;
}

void showPacks(const Context& c, const WordPositions& positions, const std::vector<const GrammarPack*>& packs,
               const std::string& title) {
    c.out << "\n--- Grammar: " << title << " ---\n";
    for (std::size_t i = 0; i < packs.size(); ++i) {
        const GrammarPack& pack = *packs[i];
        c.out << i + 1 << ". " << pack.title << "   ";
        if (!unlocked(c.data, positions, pack)) {
            c.out << "[locked: " << lockText(c.data, pack) << "]\n";
        } else if (!wasPractised(pack, c.data.grammarProgress)) {
            c.out << "NEW\n";
        } else {
            c.out << percent(packPercent(pack, c.data.grammarProgress)) << " %\n";
        }
    }
    c.out << "0. Back\n" << jumpBar() << "\nYour choice: ";
}

} // namespace

std::string grammarMenuLabel(const LevelData& data, std::size_t position) {
    const std::size_t count = packsAt(data.grammarPacks, position, wordPositions(data.chain)).size();
    if (count == 0) return "Grammar (no packs yet)";
    return "Grammar (" + std::to_string(count) + (count == 1 ? " pack)" : " packs)");
}

std::vector<std::string> unlockedPackKeys(const LevelData& data) {
    const WordPositions positions = wordPositions(data.chain);
    std::vector<std::string> keys;
    for (const GrammarPack& pack : data.grammarPacks) {
        if (unlocked(data, positions, pack)) keys.push_back(keyOf(pack));
    }
    return keys;
}

void announceNewPacks(const LevelData& data, const std::vector<std::string>& before,
                      const std::vector<std::string>& chapterTitles, std::ostream& out) {
    const WordPositions positions = wordPositions(data.chain);
    for (const GrammarPack& pack : data.grammarPacks) {
        if (std::find(before.begin(), before.end(), keyOf(pack)) != before.end()) continue;
        if (!unlocked(data, positions, pack)) continue;
        const std::optional<std::size_t> home = packHomePosition(pack, positions);
        out << "\n******************************************\n";
        out << "*  New grammar pack: " << pack.title << "\n";
        if (home && *home <= chapterTitles.size()) {
            out << "*  " << chapterTitles[*home - 1] << ", menu item 4 \"Grammar\"\n";
        }
        out << "******************************************\n";
    }
}

Jump runGrammarMenu(AppSession& session, LevelData& data, std::size_t position, const std::string& title,
                    std::mt19937& random, std::istream& in, std::ostream& out) {
    const WordPositions positions = wordPositions(data.chain);
    const std::vector<const GrammarPack*> packs = packsAt(data.grammarPacks, position, positions);
    if (packs.empty()) {
        out << "[Info] There are no grammar packs for this chapter yet.\n";
        return Jump::None;
    }
    Context c{session, data, random, in, out};
    while (true) {
        showPacks(c, positions, packs, title);
        const MenuChoice choice = readMenuChoice(in, out);
        if (choice.jump != Jump::None) return choice.jump;
        if (choice.number == 0) return Jump::None;
        const std::size_t number = static_cast<std::size_t>(choice.number);
        if (number > packs.size()) {
            out << "[Error] Invalid choice! Please try again.\n";
        } else if (!unlocked(data, positions, *packs[number - 1])) {
            out << "[Info] This pack is locked: " << lockText(data, *packs[number - 1])
                << ". Learn the words of the chapters so far (box 1 or higher in one direction).\n";
        } else if (const Jump jump = runPack(c, *packs[number - 1]); jump != Jump::None) {
            return jump;
        }
    }
}
