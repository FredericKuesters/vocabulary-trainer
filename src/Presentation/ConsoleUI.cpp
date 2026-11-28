#include "Presentation/ConsoleUI.h"

#include "Engine/Leitner.h"
#include "Storage/LegacyCardFile.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>

namespace {

// Return values of editCardMenu (values as in the original program).
constexpr int kBackToMainMenu = 4;
constexpr int kBackToList = 5;
constexpr std::size_t kPageSize = 20;

void discardInputLine() {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

std::string languageName(const std::string& fileName) {
    return fileName.substr(0, fileName.find('.'));
}

// ---------- Learning ----------

// Keeps asking until the input is not a hint request ("?").
std::string askCard(const Card& card) {
    std::string input;
    while (true) {
        std::cout << "\nWhat does this word mean: " << card.foreignWord << "?\n";
        std::cout << "Your answer (German) [or type ? for a hint]: ";
        std::getline(std::cin, input);
        if (input != "?") {
            return input;
        }
        std::cout << "\n [? Help ?]\n";
        std::cout << "Meaning/definition: " << card.hint << "\n";
    }
}

void showResult(const Card& card, bool correct) {
    if (correct) {
        std::cout << "Correct! Well done!\n";
        if (!card.exampleSentence.empty()) {
            std::cout << "Example sentence: " << card.exampleSentence << "\n";
        }
    } else {
        std::cout << "Wrong. The correct answer is: " << card.translation << "\n";
    }
}

// ---------- Editing ----------

void editField(std::string& field, const std::string& prompt, const std::string& message) {
    std::cout << prompt << " (current: " << field << "):\n";
    std::getline(std::cin, field);
    std::cout << "[Info] " << message << "\n";
}

void showEditMenu(const Card& card) {
    std::cout << "\n --- Edit entry ---\n";
    std::cout << "1. Foreign word     : " << card.foreignWord << "\n";
    std::cout << "2. Translation      : " << card.translation << "\n";
    std::cout << "3. Hint             : " << card.hint << "\n";
    std::cout << "4. Example sentence : " << card.exampleSentence << "\n\n";
    std::cout << "5. Save/cancel editing and return to the main menu.\n";
    std::cout << "6. Save/cancel editing and return to the list.\n";
    std::cout << "Your choice: ";
}

// Performs one field edit. Returns true if a field was changed.
bool applyEdit(Card& card, int choice) {
    switch (choice) {
        case 1: editField(card.foreignWord, "New foreign word", "Foreign word updated!"); return true;
        case 2: editField(card.translation, "New translation", "Translation updated!"); return true;
        case 3: editField(card.hint, "New hint", "Hint updated!"); return true;
        case 4: editField(card.exampleSentence, "New example sentence", "Example sentence updated!"); return true;
        default: std::cout << "[Error] Invalid choice!\n"; return false;
    }
}

// ---------- Finding ----------

void showEntry(std::size_t number, const Card& card) {
    std::cout << number << ". " << card.foreignWord << " # " << card.translation << "\n";
}

// Mode 1: targeted search, then pick one of the hits.
void searchAndEdit(std::vector<Card>& cards, const std::string& languageFile) {
    std::cout << "Enter the word you are looking for (or part of it): ";
    std::string term;
    std::getline(std::cin, term);

    std::cout << "\nMatches found: \n";
    const std::vector<std::size_t> hits = searchCards(cards, term);
    for (std::size_t i = 0; i < hits.size(); ++i) {
        showEntry(i + 1, cards[hits[i]]);
    }
    if (hits.empty()) {
        std::cout << "[Info] No word matches this search term.\n";
        return;
    }

    while (true) {
        std::cout << "\nWhich match number do you want to edit? (0 to cancel): ";
        std::string input;
        std::cin >> input;
        if (input == "0") {
            std::cout << "[Info] Search cancelled. Back to the main menu.\n";
            return;
        }
        try {
            const int number = std::stoi(input);
            if (number >= 1 && static_cast<std::size_t>(number) <= hits.size()) {
                editCardMenu(cards, hits[number - 1], languageFile);
                return; // Both exits (main menu / list) end here.
            }
            std::cout << "[Error] This number is not in the list of matches. Please try again!\n";
        } catch (const std::exception&) {
            std::cout << "[Error] Invalid input! Please enter a number.\n";
        }
    }
}

void showPage(const std::vector<Card>& cards, std::size_t start) {
    std::cout << "\n--- Word list (page " << (start / kPageSize) + 1 << ") ---\n";
    const std::size_t end = std::min(start + kPageSize, cards.size());
    for (std::size_t i = start; i < end; ++i) {
        showEntry(i + 1, cards[i]);
    }
}

// Mode 2: browsing page by page. Returns true if the user wants to go back to the main menu.
bool editByNumber(std::vector<Card>& cards, const std::string& input, const std::string& languageFile) {
    try {
        const int number = std::stoi(input);
        if (number >= 1 && static_cast<std::size_t>(number) <= cards.size()) {
            return editCardMenu(cards, number - 1, languageFile) == kBackToMainMenu;
        }
    } catch (const std::exception&) {
        std::cout << "[Error] Invalid input!\n";
    }
    return false;
}

void browseAndEdit(std::vector<Card>& cards, const std::string& languageFile) {
    std::size_t start = 0;
    while (true) {
        showPage(cards, start);
        std::cout << "\n[Options]: Enter a number to edit, 'n' for next, 'p' for previous, 'q' to quit: ";
        std::string input;
        std::cin >> input;

        if (input == "n") {
            if (start + kPageSize < cards.size()) start += kPageSize;
            else std::cout << "[Info] You are already on the last page.\n";
        } else if (input == "p") {
            if (start >= kPageSize) start -= kPageSize;
            else std::cout << "[Info] You are already on the first page.\n";
        } else if (input == "q") {
            return;
        } else if (editByNumber(cards, input, languageFile)) {
            return;
        }
    }
}

// ---------- Languages ----------

void switchToLanguage(std::string& languageFile, std::vector<Card>& cards, const std::string& file) {
    languageFile = file;
    std::cout << "Language switched to: " << languageName(languageFile) << "\n";
    cards.clear();
    loadCards(cards, languageFile);
}

void createLanguage(std::string& languageFile, std::vector<Card>& cards) {
    std::string newLanguage;
    std::cout << "Name of the new language: ";
    std::cin >> newLanguage;

    const std::string newFileName = newLanguage + ".txt";
    createEmptyLanguageFile(newFileName);
    std::cout << "File " << newFileName << " was created successfully!\n";

    languageFile = newFileName;
    cards.clear();
    std::cout << "Switched to the new, empty file.\n";
}

void showMainMenuOptions(const std::vector<Card>& cards, const std::string& languageFile) {
    std::cout << "\n--- Main menu ---\n";
    std::cout << "Active language: " << languageName(languageFile) << "\n";
    std::cout << "Words loaded: " << cards.size() << "\n\n";
    std::cout << "1. Add word\n";
    std::cout << "2. Learn words\n";
    std::cout << "3. Edit words\n";
    std::cout << "4. Switch language\n";
    std::cout << "5. Quit\n";
    std::cout << "Your choice: ";
}

} // namespace

// ==================== Public functions ====================

void loadCards(std::vector<Card>& cards, const std::string& fileName) {
    if (loadLegacyFile(fileName, cards)) {
        std::cout << "[Info] " << cards.size() << " words loaded.\n";
    } else {
        std::cout << "[Info] No words found. A new file is created as soon as you save words.\n";
    }
}

void saveCards(const std::vector<Card>& cards, const std::string& fileName) {
    saveLegacyFile(cards, fileName);
}

void addCardMenu(std::vector<Card>& cards, const std::string& languageFile) {
    Card card;
    std::cout << "\n--- Add a new word ---\n";
    std::cout << "Foreign word: ";
    std::getline(std::cin, card.foreignWord);
    std::cout << "German translation: ";
    std::getline(std::cin, card.translation);
    std::cout << "Grammar hint: ";
    std::getline(std::cin, card.hint);
    std::cout << "Example sentence: ";
    std::getline(std::cin, card.exampleSentence);
    card.box = kStartBox;

    cards.push_back(card);
    saveCards(cards, languageFile);
    std::cout << "[Success] Word added!\n";
}

void learnMenu(std::vector<Card>& cards, const std::string& languageFile) {
    if (cards.empty()) {
        std::cout << "[Info] There are no words yet. Please add words first (option 1).\n";
        return;
    }
    discardInputLine();

    std::random_device seed;
    std::mt19937 random(seed());
    shuffleCards(cards, random);

    std::cout << "\n--- Quiz starts ---\n";
    int box = 1;
    std::cout << "Which box do you want to learn? (1-6): ";
    std::cin >> box;
    discardInputLine();

    const std::vector<std::size_t> questions = indicesInBox(cards, box);
    int correctAnswers = 0;
    for (std::size_t index : questions) {
        Card& card = cards[index];
        const bool correct = isCorrectAnswer(card, askCard(card));
        showResult(card, correct);
        applyAnswer(card, correct);
        if (correct) ++correctAnswers;
    }

    std::cout << "\n--- Quiz finished ---\n";
    if (questions.empty()) {
        std::cout << "[Info] Box " << box << " is currently empty!\n";
        return;
    }
    std::cout << "You knew " << correctAnswers << " of " << questions.size() << " words!\n";
    saveCards(cards, languageFile);
}

int editCardMenu(std::vector<Card>& cards, std::size_t selectedIndex, const std::string& languageFile) {
    if (selectedIndex >= cards.size()) {
        return 0;
    }
    discardInputLine();
    bool changed = false;

    while (true) {
        showEditMenu(cards[selectedIndex]);
        int choice = 0;
        std::cin >> choice;
        discardInputLine();

        if (choice == 5 || choice == 6) {
            if (changed) saveCards(cards, languageFile);
            return choice == 5 ? kBackToMainMenu : kBackToList;
        }
        if (applyEdit(cards[selectedIndex], choice)) {
            changed = true;
        }
        if (changed) saveCards(cards, languageFile);
    }
}

void findCardMenu(std::vector<Card>& cards, const std::string& languageFile) {
    if (cards.empty()) {
        std::cout << "[Info] There are no words to edit! Please add words first (option 1).\n";
        return;
    }
    std::cout << "\n--- How do you want to find the word? ---\n";
    std::cout << "1. Search (find a specific word)\n";
    std::cout << "2. Browse the list (page by page)\n";
    std::cout << "Your choice: ";
    int mode;
    std::cin >> mode;
    discardInputLine();

    if (mode == 1) searchAndEdit(cards, languageFile);
    else if (mode == 2) browseAndEdit(cards, languageFile);
    else std::cout << "[Error] Invalid option!\n";
}

void switchLanguageMenu(std::string& languageFile, std::vector<Card>& cards) {
    std::cout << "\n--- Language menu ---\n";
    std::cout << "Languages in this folder:\n";

    const std::vector<std::string> files = findLanguageFiles(std::filesystem::current_path());
    for (std::size_t i = 0; i < files.size(); ++i) {
        std::cout << i + 1 << ". " << languageName(files[i]) << "\n";
    }
    const int newLanguageOption = static_cast<int>(files.size()) + 1;
    std::cout << newLanguageOption << ". Add a new language\n";
    std::cout << "Choose an option: ";
    int choice;
    std::cin >> choice;

    if (choice >= 1 && choice < newLanguageOption) {
        switchToLanguage(languageFile, cards, files[choice - 1]);
    } else if (choice == newLanguageOption) {
        createLanguage(languageFile, cards);
    }
}

void showMainMenu(std::vector<Card>& cards, std::string& languageFile) {
    int choice = 0;
    do {
        showMainMenuOptions(cards, languageFile);
        std::cin >> choice;
        switch (choice) {
            case 1: addCardMenu(cards, languageFile); break;
            case 2: learnMenu(cards, languageFile); break;
            case 3: findCardMenu(cards, languageFile); break;
            case 4: switchLanguageMenu(languageFile, cards); break;
            case 5: std::cout << "[Info] Goodbye!\n"; break;
            default: std::cout << "[Error] Invalid input! Please try again.\n"; break;
        }
    } while (choice != 5);
}
