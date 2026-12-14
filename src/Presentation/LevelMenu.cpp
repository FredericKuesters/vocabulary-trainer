#include "Presentation/LevelMenu.h"

#include "Engine/Collisions.h"
#include "Engine/GapQuiz.h"
#include "Engine/Leitner.h"
#include "Engine/LevelNavigation.h"
#include "Engine/LevelRound.h"
#include "Presentation/ConsoleInput.h"
#include "Presentation/GapQuizDialog.h"
#include "Presentation/GrammarMenu.h"
#include "Presentation/StudyQuiz.h"
#include "Storage/LevelStore.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <random>
#include <sstream>

namespace {

struct Context {
    AppSession& session;
    LevelData& data;
    std::istream& in;
    std::ostream& out;
};

long percent(double value) {
    return std::lround(value);
}

std::string twoDigits(std::size_t number) {
    std::ostringstream text;
    text << std::setw(2) << std::setfill('0') << number;
    return text.str();
}

// Number of a chapter inside its level ("03") and its display name.
std::string chapterTitle(const LevelChain& chain, std::size_t position) {
    const LevelChapter& chapter = chain[position - 1];
    const std::vector<std::size_t> inLevel = levelPositions(chain, chapter.level);
    std::size_t number = 1;
    while (inLevel[number - 1] != position) ++number;
    return twoDigits(number) + " " + topicDisplayName(chapter.topic);
}

// "A1 - 11 Home" for every chain position (index = position - 1).
std::vector<std::string> chapterTitles(const LevelChain& chain) {
    std::vector<std::string> titles;
    for (std::size_t position = 1; position <= chain.size(); ++position) {
        titles.push_back(chain[position - 1].level + " - " + chapterTitle(chain, position));
    }
    return titles;
}

bool levelUnlocked(const LevelData& data, const std::string& level) {
    const std::vector<std::size_t> positions = levelPositions(data.chain, level);
    return !positions.empty() && positions.front() <= data.unlocked;
}

std::size_t unlockedInLevel(const LevelData& data, const std::string& level) {
    std::size_t count = 0;
    for (std::size_t position : levelPositions(data.chain, level)) {
        if (position <= data.unlocked) ++count;
    }
    return count;
}

std::string languageTitle(const Context& c) {
    return c.session.target().name + ", " + directionLabel(c.session, c.session.direction);
}

// ---------- round ----------

std::vector<StudyItem> roundItems(const Context& c, std::size_t position, const std::vector<std::size_t>& words) {
    const LevelChapter& chapter = c.data.chain[position - 1];
    const std::vector<StudyItem> all = chapterItems(chapter, c.session.direction, c.session.targetLanguage,
                                                    c.session.nativeLanguage);
    std::vector<StudyItem> items;
    for (std::size_t word : words) items.push_back(all[word]);

    std::vector<StudyItem> pool;  // collisions are searched in the whole chain of the language
    for (const LevelChapter& other : c.data.chain) {
        const std::vector<StudyItem> otherItems = chapterItems(other, c.session.direction, c.session.targetLanguage,
                                                               c.session.nativeLanguage);
        pool.insert(pool.end(), otherItems.begin(), otherItems.end());
    }
    const std::string questionLanguage = questionLanguageOf(c.session.direction, c.session.targetLanguage,
                                                            c.session.nativeLanguage);
    attachCollidingAnswers(items, pool, c.session.profiles.at(questionLanguage));
    return items;
}

void reportUnlocks(const Context& c, const UnlockNews& news) {
    if (!news.chapters.empty()) c.out << "\n";
    for (std::size_t position : news.chapters) {
        c.out << "*** Chapter " << chapterTitle(c.data.chain, position) << " ("
              << c.data.chain[position - 1].level << ") unlocked! ***\n";
    }
    for (const std::string& level : news.levels) {
        if (level != c.data.chain.front().level) c.out << "*** Level " << level << " unlocked! ***\n";
    }
}

// Plays one round and saves the answered words. Returns the quiz shortcut the user typed, if any.
Jump playRound(Context& c, std::size_t position, const std::vector<std::size_t>& words) {
    if (words.empty()) {
        c.out << "[Info] There are no words to learn here.\n";
        return Jump::None;
    }
    const LevelChapter& chapter = c.data.chain[position - 1];
    const long before = percent(chapterPercent(chapter, c.data.progress));
    const std::vector<std::string> packsBefore = unlockedPackKeys(c.data);
    const StudySummary summary = runStudyQuiz(roundItems(c, position, words), c.data.progress, c.session.profiles,
                                              c.in, c.out);
    if (summary.cancelled) c.out << "\n[Info] Round cancelled (input ended). The current word was not graded.\n";
    if (summary.jump != Jump::None) c.out << "\n[Info] Round stopped. The current word was not graded.\n";

    c.out << "\n--- Round finished ---\n";
    c.out << "You knew " << summary.correct << " of " << summary.answered << " words";
    if (summary.almost > 0) c.out << " (" << summary.almost << " almost - check the accents)";
    c.out << ".\n";
    c.out << "Chapter " << chapterTitle(c.data.chain, position) << ": " << before << " % -> "
          << percent(chapterPercent(chapter, c.data.progress)) << " %\n";
    if (summary.answered == 0) return summary.jump;

    if (!saveLevelProgress(c.session.root, c.data)) c.out << "[Error] Could not save the progress.\n";
    announceNewPacks(c.data, packsBefore, chapterTitles(c.data.chain), c.out);
    const std::size_t unlockedBefore = c.data.unlocked;
    c.data.unlocked = unlockedChapterCount(c.data.chain, c.data.progress, unlockedBefore);
    if (c.data.unlocked > unlockedBefore) {
        if (!saveLevelUnlock(c.session.root, c.data)) c.out << "[Error] Could not save the unlocked chapters.\n";
        reportUnlocks(c, unlockNews(c.data.chain, unlockedBefore, c.data.unlocked));
    }
    return summary.jump;
}

// Plays one gap text round and saves the gap boxes. Gap texts do not unlock chapters.
Jump playGapRound(Context& c, std::size_t position, std::mt19937& random) {
    const LevelChapter& chapter = c.data.chain[position - 1];
    const LanguageProfile& target = c.session.target();
    const std::vector<GapItem> items = gapRoundItems(chapter, c.data.gapProgress, kRoundSize, target, random);
    if (items.empty()) {
        c.out << "[Info] There are no gap sentences in this chapter.\n";
        return Jump::None;
    }
    const long before = percent(progressPercent(chapter.ids(), c.data.gapProgress));
    const StudySummary summary = runGapQuiz(items, c.data.gapProgress, target, c.in, c.out);
    if (summary.cancelled) c.out << "\n[Info] Round cancelled (input ended). The current sentence was not graded.\n";
    if (summary.jump != Jump::None) c.out << "\n[Info] Round stopped. The current sentence was not graded.\n";

    c.out << "\n--- Gap text round finished ---\n";
    c.out << "You knew " << summary.correct << " of " << summary.answered << " gaps";
    if (summary.almost > 0) c.out << " (" << summary.almost << " almost - check the accents)";
    c.out << ".\n";
    c.out << "Gap texts " << chapterTitle(c.data.chain, position) << ": " << before << " % -> "
          << percent(progressPercent(chapter.ids(), c.data.gapProgress)) << " %\n";
    if (summary.answered > 0 && !saveGapProgress(c.session.root, c.data)) {
        c.out << "[Error] Could not save the gap text progress.\n";
    }
    return summary.jump;
}

// ---------- chapter ----------

void showChapterMenu(const Context& c, std::size_t position) {
    const LevelChapter& chapter = c.data.chain[position - 1];
    c.out << "\n--- " << chapter.level << " - " << chapterTitle(c.data.chain, position) << " ("
          << directionLabel(c.session, c.session.direction) << ") ---\n";
    c.out << chapter.nativeTerms.size() << " words - " << percent(chapterPercent(chapter, c.data.progress))
          << " % - lowest box: " << lowestBox(chapter, c.data.progress) << "\n";
    c.out << "Words per box:";
    const std::vector<std::size_t> counts = boxCounts(chapter, c.data.progress);
    for (std::size_t box = 0; box < counts.size(); ++box) c.out << "  " << box << ": " << counts[box];
    c.out << "\nGap texts: " << percent(progressPercent(chapter.ids(), c.data.gapProgress)) << " %\n";
    c.out << "\n1. Learn a round (" << kRoundSize << " words, lowest boxes first)\n";
    c.out << "2. Learn one box (0-6)\n";
    c.out << "3. Gap text round (" << kRoundSize << " sentences, choose or type the missing word)\n";
    c.out << "4. " << grammarMenuLabel(c.data, position) << "\n";
    c.out << "0. Back\n" << jumpBar() << "\nYour choice: ";
}

void rememberChapter(Context& c, std::size_t position) {
    const LevelChapter& chapter = c.data.chain[position - 1];
    c.session.lastLevel = chapter.level;
    c.session.lastChapter = ChapterRef{chapter.level, chapter.topic};
}

// Returns Jump::None for "back" (0); every other jump except Jump::Chapter goes to the caller.
// Progress is saved after every round, so nothing is lost by a jump.
Jump runChapter(Context& c, std::size_t position) {
    rememberChapter(c, position);
    std::random_device seed;
    std::mt19937 random(seed());
    while (true) {
        showChapterMenu(c, position);
        const MenuChoice choice = readMenuChoice(c.in, c.out);
        if (choice.jump == Jump::Chapter) continue;  // already here
        if (choice.jump != Jump::None) return choice.jump;
        if (choice.number == 0) return Jump::None;
        const LevelChapter& chapter = c.data.chain[position - 1];
        Jump jump = Jump::None;
        if (choice.number == 1) {
            jump = playRound(c, position, roundPositions(chapter, c.data.progress, kRoundSize, random));
        } else if (choice.number == 2) {
            const std::optional<MenuChoice> box = askBoxToLearn(c.in, c.out);
            if (!box || box->jump == Jump::Chapter) continue;  // invalid box, or already here
            if (box->jump != Jump::None) return box->jump;
            jump = playRound(c, position, boxPositions(chapter, c.data.progress, box->number, random));
        } else if (choice.number == 3) {
            jump = playGapRound(c, position, random);
        } else if (choice.number == 4) {
            const std::string title = chapter.level + " - " + chapterTitle(c.data.chain, position);
            jump = runGrammarMenu(c.session, c.data, position, title, random, c.in, c.out);
        } else {
            c.out << "[Error] Invalid choice! Please try again.\n";
        }
        if (jump != Jump::None && jump != Jump::Chapter) return jump;  // the round is already saved
    }
}

// ---------- level ----------

void showChapters(const Context& c, const std::string& level, const std::vector<std::size_t>& positions) {
    c.out << "\n--- " << level << " (" << languageTitle(c) << ") --- "
          << percent(levelPercent(c.data.chain, level, c.data.progress)) << " %\n";
    for (std::size_t i = 0; i < positions.size(); ++i) {
        const LevelChapter& chapter = c.data.chain[positions[i] - 1];
        c.out << std::setw(2) << i + 1 << ". " << std::left << std::setw(20) << topicDisplayName(chapter.topic)
              << std::right;
        if (positions[i] <= c.data.unlocked) {
            c.out << std::setw(3) << chapter.nativeTerms.size() << " words  " << std::setw(3)
                  << percent(chapterPercent(chapter, c.data.progress)) << " %\n";
        } else {
            c.out << "[locked]\n";
        }
    }
    c.out << "\n" << jumpBar() << "\nChoose a chapter (0 = back): ";
}

// Opens a chapter from the chapter list. Returns Jump::None to stay in this list.
Jump openChapter(Context& c, std::size_t position) {
    const Jump jump = runChapter(c, position);
    return jump == Jump::Level ? Jump::None : jump;  // "level" is this chapter list
}

// Chapter list of one level. `openFirst` (chain position, 0 = none) is opened right away.
// Returns Jump::None for "back" (0); every other jump except Jump::Level goes to the caller.
Jump runLevel(Context& c, const std::string& level, std::size_t openFirst) {
    c.session.lastLevel = level;
    if (openFirst != 0) {
        const Jump jump = openChapter(c, openFirst);
        if (jump != Jump::None) return jump;
    }
    const std::vector<std::size_t> positions = levelPositions(c.data.chain, level);
    while (true) {
        showChapters(c, level, positions);
        const MenuChoice choice = readMenuChoice(c.in, c.out);
        if (choice.jump == Jump::Level) continue;  // already here
        if (choice.jump != Jump::None) return choice.jump;
        if (choice.number == 0) return Jump::None;
        const std::size_t number = static_cast<std::size_t>(choice.number);
        if (number > positions.size()) {
            c.out << "[Error] Invalid choice! Please try again.\n";
        } else if (positions[number - 1] > c.data.unlocked) {
            c.out << "[Info] Chapter " << twoDigits(number)
                  << " is locked. Move every word of the unlocked chapters up a box to unlock more.\n";
        } else if (const Jump jump = openChapter(c, positions[number - 1]); jump != Jump::None) {
            return jump;
        }
    }
}

// Opens the target of a level or chapter jump. Returns the next jump for the caller.
Jump followJump(Context& c, Jump jump) {
    if (jump == Jump::Level) {
        return runLevel(c, jumpLevel(c.data.chain, c.data.unlocked, c.session.lastLevel), 0);
    }
    const std::size_t position = jumpChapter(c.data.chain, c.data.unlocked, c.session.lastChapter);
    return runLevel(c, c.data.chain[position - 1].level, position);
}

void showLevels(const Context& c, const std::vector<std::string>& levels) {
    c.out << "\n--- Level Mode (" << languageTitle(c) << ") ---\n";
    c.out << "Overall: " << percent(languagePercent(c.data.chain, c.data.progress)) << " %\n";
    c.out << "Word lists are read-only. Your own words: My Words.\n\n";
    for (std::size_t i = 0; i < levels.size(); ++i) {
        const std::size_t chapters = levelPositions(c.data.chain, levels[i]).size();
        c.out << i + 1 << ". " << levels[i] << "   ";
        if (levelUnlocked(c.data, levels[i])) {
            c.out << chapters << " chapters   " << percent(levelPercent(c.data.chain, levels[i], c.data.progress))
                  << " %   (unlocked: " << unlockedInLevel(c.data, levels[i]) << " of " << chapters << ")\n";
        } else {
            c.out << "[locked]\n";
        }
    }
    c.out << "\n0. Back\n" << jumpBar() << "\nYour choice: ";
}

void reportLoadProblems(const LevelLoad& load, std::ostream& out) {
    for (const std::string& warning : load.warnings) out << "[Warning] " << warning << "\n";
    if (load.ok) return;
    out << "\n[Error] Level Mode cannot be opened because a file is invalid:\n";
    for (const std::string& error : load.errors) out << "  " << error << "\n";
    out << "Please fix or remove the file. Nothing was changed.\n";
}

} // namespace

std::string topicDisplayName(const std::string& topic) {
    std::string name = topic;
    for (char& ch : name) {
        if (ch == '_') ch = ' ';
    }
    if (!name.empty()) name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
    return name;
}

std::string levelModeSummary(const AppSession& session) {
    const LevelLoad load = loadLevelData(session.root, session.targetLanguage, session.nativeLanguage, session.direction);
    if (!load.ok) return "Level Mode: file error";
    const LevelData& data = load.data;
    if (data.chain.empty()) return "Level Mode: no word lists yet";
    const std::string& level = data.chain[data.unlocked - 1].level;
    return "Level Mode: " + std::to_string(percent(languagePercent(data.chain, data.progress))) + " % (" + level +
           " " + std::to_string(percent(levelPercent(data.chain, level, data.progress))) + " %)";
}

Jump runLevelMode(AppSession& session, Jump entry, std::istream& in, std::ostream& out) {
    LevelLoad load = loadLevelData(session.root, session.targetLanguage, session.nativeLanguage, session.direction);
    reportLoadProblems(load, out);
    if (!load.ok) return Jump::None;
    if (load.data.chain.empty()) {
        out << "[Info] There are no word lists for " << session.target().name << " yet.\n";
        return Jump::None;
    }
    Context c{session, load.data, in, out};
    const std::vector<std::string> levels = chainLevels(load.data.chain);
    Jump pending = entry;
    while (true) {
        if (pending == Jump::Level || pending == Jump::Chapter) {
            pending = followJump(c, pending);
            continue;
        }
        if (pending != Jump::None) return pending;  // main menu or quit
        showLevels(c, levels);
        const MenuChoice choice = readMenuChoice(in, out);
        pending = choice.jump;
        if (pending != Jump::None) continue;
        if (choice.number == 0) return Jump::None;
        const std::size_t number = static_cast<std::size_t>(choice.number);
        if (number > levels.size()) {
            out << "[Error] Invalid choice! Please try again.\n";
        } else if (!levelUnlocked(load.data, levels[number - 1])) {
            out << "[Info] Level " << levels[number - 1] << " is locked.\n";
        } else {
            pending = runLevel(c, levels[number - 1], 0);
        }
    }
}
