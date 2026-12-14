#include "Presentation/GrammarMenu.h"

#include "Engine/GapText.h"
#include "Engine/GrammarQuiz.h"
#include "Presentation/GrammarQuizDialog.h"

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

int bestBox(const LevelData& data, const LevelChapter& chapter) {
    return bestLowestBox(chapter, data.progress, data.otherProgress);
}

bool unlocked(const LevelData& data, const LevelChapter& chapter, const GrammarPack& pack) {
    return isPackUnlocked(pack, bestBox(data, chapter), data.grammarProgress);
}

void readPack(const GrammarPack& pack, std::ostream& out) {
    out << "\n=== " << pack.title << " ===\n" << pack.rule << "\n\nExamples:\n";
    for (const GrammarExercise& exercise : pack.exercises) {
        if (exercise.stage != GrammarStage::Example) continue;
        out << "  " << filledText(exerciseGaps(exercise)) << "  -  " << exercise.answer << "\n";
    }
    out << "\nTypical mistake:\n  Wrong: " << pack.mistake << "\n  Right: " << pack.correction << "\n";
}

// Plays one round and saves it. Returns the quiz shortcut the user typed, if any.
Jump practise(Context& c, const GrammarPack& pack) {
    const std::vector<const GrammarExercise*> round = grammarRound(pack, c.data.grammarProgress, kGrammarRoundSize,
                                                                   c.random);
    const long before = percent(packPercent(pack, c.data.grammarProgress));
    const StudySummary summary = runGrammarQuiz(round, pack.rule, c.data.grammarProgress, c.session.target(),
                                                c.in, c.out);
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

void showPacks(const Context& c, const LevelChapter& chapter, const std::vector<const GrammarPack*>& packs,
               const std::string& title) {
    c.out << "\n--- Grammar: " << title << " ---\n";
    for (std::size_t i = 0; i < packs.size(); ++i) {
        c.out << i + 1 << ". " << packs[i]->title << "   ";
        if (unlocked(c.data, chapter, *packs[i])) {
            c.out << percent(packPercent(*packs[i], c.data.grammarProgress)) << " %\n";
        } else {
            c.out << "[locked: every word out of box " << packs[i]->order - 1 << "]\n";
        }
    }
    c.out << "0. Back\n" << jumpBar() << "\nYour choice: ";
}

} // namespace

std::string grammarMenuLabel(const LevelData& data, const LevelChapter& chapter) {
    const std::size_t count = chapterPacks(data.grammarPacks, chapter).size();
    if (count == 0) return "Grammar (no packs yet)";
    return "Grammar (" + std::to_string(count) + (count == 1 ? " pack)" : " packs)");
}

std::vector<std::string> unlockedPackTitles(const LevelData& data, const LevelChapter& chapter) {
    std::vector<std::string> titles;
    for (const GrammarPack* pack : chapterPacks(data.grammarPacks, chapter)) {
        if (unlocked(data, chapter, *pack)) titles.push_back(pack->title);
    }
    return titles;
}

Jump runGrammarMenu(AppSession& session, LevelData& data, std::size_t position, const std::string& title,
                    std::mt19937& random, std::istream& in, std::ostream& out) {
    const LevelChapter& chapter = data.chain[position - 1];
    const std::vector<const GrammarPack*> packs = chapterPacks(data.grammarPacks, chapter);
    if (packs.empty()) {
        out << "[Info] There are no grammar packs for this chapter yet.\n";
        return Jump::None;
    }
    Context c{session, data, random, in, out};
    while (true) {
        showPacks(c, chapter, packs, title);
        const MenuChoice choice = readMenuChoice(in, out);
        if (choice.jump != Jump::None) return choice.jump;
        if (choice.number == 0) return Jump::None;
        const std::size_t number = static_cast<std::size_t>(choice.number);
        if (number > packs.size()) {
            out << "[Error] Invalid choice! Please try again.\n";
        } else if (!unlocked(data, chapter, *packs[number - 1])) {
            out << "[Info] This pack is locked. It unlocks when every word of the chapter is out of box "
                << packs[number - 1]->order - 1 << " (in one of the two directions).\n";
        } else if (const Jump jump = runPack(c, *packs[number - 1]); jump != Jump::None) {
            return jump;
        }
    }
}
