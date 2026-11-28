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
        std::cout << "\nWas bedeutet das Wort: " << card.foreignWord << "?\n";
        std::cout << "Deine Antwort (Deutsch) [Oder geben Sie ? ein für einen Tipp]: ";
        std::getline(std::cin, input);
        if (input != "?") {
            return input;
        }
        std::cout << "\n [? Hilfe ?]\n";
        std::cout << "Bedeutung/Definition: " << card.hint << "\n";
    }
}

void showResult(const Card& card, bool correct) {
    if (correct) {
        std::cout << "Richtig! Gut gemacht!\n";
        if (!card.exampleSentence.empty()) {
            std::cout << "Beispielsatz: " << card.exampleSentence << "\n";
        }
    } else {
        std::cout << "Leider falsch. Die richtige Antwort ist: " << card.translation << "\n";
    }
}

// ---------- Editing ----------

void editField(std::string& field, const std::string& prompt, const std::string& message) {
    std::cout << prompt << " (aktuell: " << field << "):\n";
    std::getline(std::cin, field);
    std::cout << "[Info] " << message << "\n";
}

void showEditMenu(const Card& card) {
    std::cout << "\n --- Eintrag Bearbeiten ---\n";
    std::cout << "1. Fremdwort   : " << card.foreignWord << "\n";
    std::cout << "2. Übersetzung : " << card.translation << "\n";
    std::cout << "3. Tipp         : " << card.hint << "\n";
    std::cout << "4. Beispielsatz : " << card.exampleSentence << "\n\n";
    std::cout << "5. Bearbeitung speichern/abbrechen und zurück zum Hauptmenü.\n";
    std::cout << "6. Bearbeitung speichern/abbrechen und zurück zum Verzeichnis.\n";
    std::cout << "Deine Wahl: ";
}

// Performs one field edit. Returns true if a field was changed.
bool applyEdit(Card& card, int choice) {
    switch (choice) {
        case 1: editField(card.foreignWord, "Neues Fremdwort", "Fremdwort aktualisiert!"); return true;
        case 2: editField(card.translation, "Neue Übersetzung", "Übersetzung aktualisiert!"); return true;
        case 3: editField(card.hint, "Neuer Tipp", "Tipp aktualisiert!"); return true;
        case 4: editField(card.exampleSentence, "Neuer Beispielsatz", "Beispielsatz aktualisiert!"); return true;
        default: std::cout << "[Fehler] Ungültige Wahl!\n"; return false;
    }
}

// ---------- Finding ----------

void showEntry(std::size_t number, const Card& card) {
    std::cout << number << ". " << card.foreignWord << " # " << card.translation << "\n";
}

// Mode 1: targeted search, then pick one of the hits.
void searchAndEdit(std::vector<Card>& cards, const std::string& languageFile) {
    std::cout << "Geben Sie das gesuchte Wort (oder einen Teil davon) ein: ";
    std::string term;
    std::getline(std::cin, term);

    std::cout << "\nGefundene Treffer: \n";
    const std::vector<std::size_t> hits = searchCards(cards, term);
    for (std::size_t i = 0; i < hits.size(); ++i) {
        showEntry(i + 1, cards[hits[i]]);
    }
    if (hits.empty()) {
        std::cout << "[Info] Kein Wort mit diesem Suchbegriff gefunden.\n";
        return;
    }

    while (true) {
        std::cout << "\nWelche Nummer aus den Treffern möchten Sie korrigieren? (oder 0 für Abbrechen): ";
        std::string input;
        std::cin >> input;
        if (input == "0") {
            std::cout << "[Info] Suche abgebrochen. Zurück zum Hauptmenü.\n";
            return;
        }
        try {
            const int number = std::stoi(input);
            if (number >= 1 && static_cast<std::size_t>(number) <= hits.size()) {
                editCardMenu(cards, hits[number - 1], languageFile);
                return; // Both exits (main menu / list) end here.
            }
            std::cout << "[Fehler] Diese Nummer existiert nicht in den Treffern. Bitte versuchen Sie es erneut!\n";
        } catch (const std::exception&) {
            std::cout << "[Fehler] Ungültige Eingabe! Bitte geben Sie eine Nummer ein.\n";
        }
    }
}

void showPage(const std::vector<Card>& cards, std::size_t start) {
    std::cout << "\n--- Vokabel Liste (Seite " << (start / kPageSize) + 1 << ") ---\n";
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
        std::cout << "[Fehler] Ungültige Eingabe!\n";
    }
    return false;
}

void browseAndEdit(std::vector<Card>& cards, const std::string& languageFile) {
    std::size_t start = 0;
    while (true) {
        showPage(cards, start);
        std::cout << "\n[Optionen]: Tippen Sie die Zahl zum Korrigieren, 'w' für weiter, 'z' für zurück, 'a' für Abbrechen ein: ";
        std::string input;
        std::cin >> input;

        if (input == "w") {
            if (start + kPageSize < cards.size()) start += kPageSize;
            else std::cout << "[Info] Sie sind schon auf der letzten Seite.\n";
        } else if (input == "z") {
            if (start >= kPageSize) start -= kPageSize;
            else std::cout << "[Info] Sie sind schon auf der ersten Seite.\n";
        } else if (input == "a") {
            return;
        } else if (editByNumber(cards, input, languageFile)) {
            return;
        }
    }
}

// ---------- Languages ----------

void switchToLanguage(std::string& languageFile, std::vector<Card>& cards, const std::string& file) {
    languageFile = file;
    std::cout << "Sprache gewechselt zu: " << languageName(languageFile) << "\n";
    cards.clear();
    loadCards(cards, languageFile);
}

void createLanguage(std::string& languageFile, std::vector<Card>& cards) {
    std::string newLanguage;
    std::cout << "Wie heißt die neue Sprache?: ";
    std::cin >> newLanguage;

    const std::string newFileName = newLanguage + ".txt";
    createEmptyLanguageFile(newFileName);
    std::cout << "Datei " << newFileName << " wurde erfolgreich erstellt!\n";

    languageFile = newFileName;
    cards.clear();
    std::cout << "Sprache wurde auf die neue, leere Datei gewechselt.\n";
}

void showMainMenuOptions(const std::vector<Card>& cards, const std::string& languageFile) {
    std::cout << "\n--- Hauptmenü ---\n";
    std::cout << "Aktive Sprache :" << languageName(languageFile) << "\n";
    std::cout << "Aktuelle Vokabeln im System:" << cards.size() << "\n\n";
    std::cout << "1. Vokabeln eingeben\n";
    std::cout << "2. Vokabeln lernen\n";
    std::cout << "3. Vokabeln korrigieren\n";
    std::cout << "4. Sprachen wechseln\n";
    std::cout << "5. Beenden\n";
    std::cout << "Deine Wahl: ";
}

} // namespace

// ==================== Public functions ====================

void loadCards(std::vector<Card>& cards, const std::string& fileName) {
    if (loadLegacyFile(fileName, cards)) {
        std::cout << "[Info] " << cards.size() << " Vokabeln erfolgreich geladen.\n";
    } else {
        std::cout << "[Info] Keine Vokabeln gefunden. Es wird eine neue erstellt, sobald Sie Vokabeln speichern.\n";
    }
}

void saveCards(const std::vector<Card>& cards, const std::string& fileName) {
    saveLegacyFile(cards, fileName);
}

void addCardMenu(std::vector<Card>& cards, const std::string& languageFile) {
    Card card;
    std::cout << "\n--- Neue Vokabel hinzufügen ---\n";
    std::cout << "Fremdwort eingeben: ";
    std::getline(std::cin, card.foreignWord);
    std::cout << "Deutsche Übersetzung: ";
    std::getline(std::cin, card.translation);
    std::cout << "Grammatik-Tipp: ";
    std::getline(std::cin, card.hint);
    std::cout << "Einen Beispielsatz eingeben: ";
    std::getline(std::cin, card.exampleSentence);
    card.box = kStartBox;

    cards.push_back(card);
    saveCards(cards, languageFile);
    std::cout << "[Erfolg] Vokabel wurde erfolgreich manuell hinzugefügt!\n";
}

void learnMenu(std::vector<Card>& cards, const std::string& languageFile) {
    if (cards.empty()) {
        std::cout << "[Info] Es sind keine Vokabeln vorhanden. Bitte tragen Sie erst Vokabeln ein (Option 1).\n";
        return;
    }
    discardInputLine();

    std::random_device seed;
    std::mt19937 random(seed());
    shuffleCards(cards, random);

    std::cout << "\n--- Vokabeltest startet ---\n";
    int box = 1;
    std::cout << "Welches Fach möchten Sie lernen? (1-6): ";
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

    std::cout << "\n--- Vokabeltest beendet ---\n";
    if (questions.empty()) {
        std::cout << "[Info] In Fach " << box << " befinden sich aktuell keine Vokabeln!\n";
        return;
    }
    std::cout << "Du hast " << correctAnswers << " von " << questions.size() << " Vokabeln gewusst!\n";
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
        std::cout << "[Info] Keine Vokabeln zum Korrigieren vorhanden! Bitte tragen Sie erst Vokabeln ein (Option 1).\n";
        return;
    }
    std::cout << "\n--- Wie möchten Sie die Vokabel finden? ---\n";
    std::cout << "1. Suchen (Gezielte Wortsuche)\n";
    std::cout << "2. Blättern im Verzeichnis (Seitenweise Ansicht)\n";
    std::cout << "Deine Wahl: ";
    int mode;
    std::cin >> mode;
    discardInputLine();

    if (mode == 1) searchAndEdit(cards, languageFile);
    else if (mode == 2) browseAndEdit(cards, languageFile);
    else std::cout << "[Fehler] Ungültige Option gewählt!\n";
}

void switchLanguageMenu(std::string& languageFile, std::vector<Card>& cards) {
    std::cout << "\n--- Sprachmenü ---\n";
    std::cout << "Verfügbare Sprachen im Ordner :\n";

    const std::vector<std::string> files = findLanguageFiles(std::filesystem::current_path());
    for (std::size_t i = 0; i < files.size(); ++i) {
        std::cout << i + 1 << ". " << languageName(files[i]) << "\n";
    }
    const int newLanguageOption = static_cast<int>(files.size()) + 1;
    std::cout << newLanguageOption << ". Neue Sprache hinzufügen\n";
    std::cout << "Wähle eine Option: ";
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
            case 5: std::cout << "[INFO] Du hast `Beenden` gewählt.\n"; break;
            default: std::cout << "[Fehler] Ungültige Eingabe! Bitte erneut versuchen.\n"; break;
        }
    } while (choice != 5);
}
