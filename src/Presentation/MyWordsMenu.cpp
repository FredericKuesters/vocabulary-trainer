#include "Presentation/MyWordsMenu.h"

#include "Engine/Collisions.h"
#include "Engine/Leitner.h"
#include "Presentation/ConsoleInput.h"
#include "Presentation/MyWordsDialogs.h"
#include "Presentation/StudyQuiz.h"
#include "Storage/MyWordsStore.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <random>

namespace {

constexpr std::size_t kPageSize = 20;
constexpr Direction kDirections[] = {Direction::TargetToNative, Direction::NativeToTarget};

// Everything one My Words visit works on.
struct Context {
    const AppSession& session;
    MyWordsData& data;
    std::istream& in;
    std::ostream& out;

    LanguageNames names() const { return {session.target().name, session.native().name}; }
};

std::string entryText(const MyWord& word) {
    return word.targetWord + " - " + word.nativeWord;
}

// ---------- saving ----------

void saveList(Context& c) {
    if (!saveMyWordsList(c.session.root, c.data)) {
        c.out << "[Error] Could not save the word list.\n";
    }
}

void saveProgress(Context& c, Direction direction) {
    if (!saveMyWordsProgress(c.session.root, c.data, direction)) {
        c.out << "[Error] Could not save the progress.\n";
    }
}

// ---------- overview ----------

void showMenu(const Context& c) {
    const std::vector<std::string> ids = myWordIds(c.data.words);
    c.out << "\n--- My Words (" << c.session.target().name << " - " << c.session.native().name << ") ---\n";
    c.out << c.data.words.size() << (c.data.words.size() == 1 ? " word" : " words");
    for (Direction direction : kDirections) {
        const long percent = std::lround(progressPercent(ids, c.data.progressFor(direction)));
        c.out << " | " << directionLabel(c.session, direction) << " " << percent << " %";
    }
    c.out << "\nLearning direction: " << directionLabel(c.session, c.session.direction) << "\n\n";
    c.out << "1. Learn\n2. Add word\n3. Edit word\n4. Delete word\n5. Back\n";
    c.out << "Your choice: ";
}

// ---------- learning ----------

void showBoxCounts(const Context& c, const ProgressMap& progress) {
    c.out << "Words per box:";
    for (int box = kNewBox; box <= kMaxBox; ++box) {
        c.out << "  " << box << ": " << myWordsInBox(c.data.words, progress, box).size();
    }
    c.out << "\n";
}

StudyItem itemFor(const Context& c, const MyWord& word) {
    return studyItemFromMyWord(word, c.session.direction, c.session.targetLanguage, c.session.nativeLanguage);
}

// Quiz items for the given words in random order. Collisions are searched in the whole list.
std::vector<StudyItem> shuffledItems(const Context& c, std::vector<std::size_t> positions) {
    std::random_device seed;
    std::mt19937 random(seed());
    shufflePositions(positions, random);
    std::vector<StudyItem> items;
    for (std::size_t position : positions) {
        items.push_back(itemFor(c, c.data.words[position]));
    }
    std::vector<StudyItem> pool;
    for (const MyWord& word : c.data.words) {
        pool.push_back(itemFor(c, word));
    }
    const std::string questionLanguage = questionLanguageOf(c.session.direction, c.session.targetLanguage,
                                                            c.session.nativeLanguage);
    attachCollidingAnswers(items, pool, c.session.profiles.at(questionLanguage));
    return items;
}

void reportQuiz(Context& c, const StudySummary& summary) {
    if (summary.cancelled) {
        c.out << "\n[Info] Quiz cancelled (input ended). The current word was not graded.\n";
    }
    c.out << "\n--- Quiz finished ---\n";
    c.out << "You knew " << summary.correct << " of " << summary.answered << " words";
    if (summary.almost > 0) c.out << " (" << summary.almost << " almost - check the accents)";
    c.out << ".\n";
}

void learn(Context& c) {
    if (c.data.words.empty()) {
        c.out << "[Info] No words yet. Please add words first (option 2).\n";
        return;
    }
    ProgressMap& progress = c.data.progressFor(c.session.direction);
    showBoxCounts(c, progress);
    c.out << "Which box do you want to learn? (0-6): ";
    const int box = readMenuNumber(c.in, c.out);
    if (box == kInputClosed) return;
    if (box > kMaxBox) {
        c.out << "[Error] Please choose a box from 0 to 6.\n";
        return;
    }
    const std::vector<std::size_t> positions = myWordsInBox(c.data.words, progress, box);
    if (positions.empty()) {
        c.out << "[Info] Box " << box << " is empty.\n";
        return;
    }
    const StudySummary summary = runStudyQuiz(shuffledItems(c, positions), progress, c.session.profiles, c.in, c.out);
    reportQuiz(c, summary);
    if (summary.answered > 0) saveProgress(c, c.session.direction);
}

// ---------- adding ----------

void addWord(Context& c) {
    c.out << "\n--- Add a new word ---\n";
    const std::optional<MyWord> word = readNewMyWord(nextCustomId(c.data.words), c.names(), c.in, c.out);
    if (!word) {
        c.out << "\n[Info] Input ended, word not added.\n";
        return;
    }
    c.data.words.push_back(*word);
    saveList(c);
    c.out << "[Success] Word added (" << word->id << ").\n";
}

// ---------- choosing a word ----------

void showPage(const Context& c, const std::vector<std::size_t>& hits, std::size_t start) {
    c.out << "\n--- Words (page " << start / kPageSize + 1 << ") ---\n";
    for (std::size_t i = start; i < std::min(start + kPageSize, hits.size()); ++i) {
        c.out << i + 1 << ". " << entryText(c.data.words[hits[i]]) << "\n";
    }
    c.out << "\nEnter a number, 'n' next page, 'p' previous page, 'q' cancel: ";
}

// Lets the user search and pick one word. Returns its position, or nothing if cancelled.
std::optional<std::size_t> chooseWord(Context& c) {
    if (c.data.words.empty()) {
        c.out << "[Info] No words yet. Please add words first (option 2).\n";
        return std::nullopt;
    }
    c.out << "Search (part of a word, empty = all words): ";
    const std::optional<std::string> term = readMenuText(c.in);
    if (!term) return std::nullopt;
    const std::vector<std::size_t> hits = searchMyWords(c.data.words, *term);
    if (hits.empty()) {
        c.out << "[Info] No word matches \"" << *term << "\".\n";
        return std::nullopt;
    }
    std::size_t start = 0;
    while (true) {
        showPage(c, hits, start);
        const std::optional<std::string> input = readMenuText(c.in);
        if (!input || *input == "q") return std::nullopt;
        if (*input == "n" && start + kPageSize < hits.size()) { start += kPageSize; continue; }
        if (*input == "p" && start >= kPageSize) { start -= kPageSize; continue; }
        const std::optional<int> number = parseNumber(*input);
        if (number && *number >= 1 && static_cast<std::size_t>(*number) <= hits.size()) {
            return hits[*number - 1];
        }
        c.out << "[Error] Invalid input!\n";
    }
}

// ---------- editing ----------

void showEditMenu(const Context& c, const MyWord& word) {
    const auto show = [](const std::string& value) { return value.empty() ? std::string("(empty)") : value; };
    c.out << "\n--- Edit " << word.id << " ---\n";
    const LanguageNames names = c.names();
    c.out << "1. " << names.target << " word: " << word.targetWord << "\n";
    c.out << "2. " << names.native << " word: " << word.nativeWord << "\n";
    c.out << "3. Hint: " << show(word.hint) << "\n";
    c.out << "4. " << names.target << " example: " << show(word.targetExample) << "\n";
    c.out << "5. " << names.native << " example: " << show(word.nativeExample) << "\n";
    c.out << "6. Back\nYour choice: ";
}

void editWord(Context& c) {
    const std::optional<std::size_t> position = chooseWord(c);
    if (!position) return;
    while (true) {
        showEditMenu(c, c.data.words[*position]);
        const int choice = readMenuNumber(c.in, c.out);
        if (choice == 6 || choice == kInputClosed) return;
        const FieldEdit result = editMyWordField(c.data.words[*position], choice, c.names(), c.in, c.out);
        if (result == FieldEdit::Cancelled) {
            c.out << "\n[Info] Editing cancelled (input ended). Nothing was saved.\n";
            return;
        }
        if (result == FieldEdit::Changed) saveList(c);
    }
}

// ---------- deleting ----------

void deleteWord(Context& c) {
    const std::optional<std::size_t> position = chooseWord(c);
    if (!position) return;
    const MyWord word = c.data.words[*position];
    const std::optional<bool> confirmed = askYesNo("Delete '" + entryText(word) + "'?", c.in, c.out);
    if (!confirmed || !*confirmed) {
        c.out << "[Info] Nothing deleted.\n";
        return;
    }
    removeMyWord(c.data.words, word.id);
    saveList(c);
    for (Direction direction : kDirections) {
        forgetProgress(c.data.progressFor(direction), word.id);
        saveProgress(c, direction);
    }
    c.out << "[Success] Word deleted.\n";
}

void reportLoadErrors(const std::vector<std::string>& errors, std::ostream& out) {
    out << "\n[Error] My Words cannot be opened because a file is invalid:\n";
    for (const std::string& error : errors) {
        out << "  " << error << "\n";
    }
    out << "Please fix or remove the file. Nothing was changed.\n";
}

} // namespace

std::string myWordsSummary(const AppSession& session) {
    const MyWordsLoad load = loadMyWordsData(session.root, session.targetLanguage, session.nativeLanguage);
    if (!load.ok) return "My Words: file error";
    const std::size_t count = load.data.words.size();
    const long percent = std::lround(progressPercent(myWordIds(load.data.words), load.data.progressFor(session.direction)));
    return "My Words: " + std::to_string(count) + (count == 1 ? " word, " : " words, ") + std::to_string(percent) + " %";
}

void runMyWordsMenu(const AppSession& session, std::istream& in, std::ostream& out) {
    MyWordsLoad load = loadMyWordsData(session.root, session.targetLanguage, session.nativeLanguage);
    if (!load.ok) {
        reportLoadErrors(load.errors, out);
        return;
    }
    Context c{session, load.data, in, out};
    while (true) {
        showMenu(c);
        switch (readMenuNumber(in, out)) {
            case 1: learn(c); break;
            case 2: addWord(c); break;
            case 3: editWord(c); break;
            case 4: deleteWord(c); break;
            case 5:
            case kInputClosed: return;
            default: out << "[Error] Invalid choice! Please try again.\n"; break;
        }
    }
}
