#ifndef VOCABULARY_TRAINER_PRESENTATION_CONSOLEUI_H
#define VOCABULARY_TRAINER_PRESENTATION_CONSOLEUI_H

#include "Engine/Card.h"

#include <cstddef>
#include <string>
#include <vector>

// Console user interface. Uses Engine/ and Storage/ for logic and files.

void loadCards(std::vector<Card>& cards, const std::string& fileName);
void saveCards(const std::vector<Card>& cards, const std::string& fileName);

void addCardMenu(std::vector<Card>& cards, const std::string& languageFile);
void learnMenu(std::vector<Card>& cards, const std::string& languageFile);
int editCardMenu(std::vector<Card>& cards, std::size_t selectedIndex, const std::string& languageFile);
void findCardMenu(std::vector<Card>& cards, const std::string& languageFile);
void switchLanguageMenu(std::string& languageFile, std::vector<Card>& cards);
void showMainMenu(std::vector<Card>& cards, std::string& languageFile);

#endif // VOCABULARY_TRAINER_PRESENTATION_CONSOLEUI_H
