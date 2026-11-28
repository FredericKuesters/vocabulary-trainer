#include "Presentation/ConsoleUI.h"

#include <string>
#include <vector>

int main() {
    std::string languageFile = "Spanisch.txt";
    std::vector<Card> cards;
    loadCards(cards, languageFile);
    showMainMenu(cards, languageFile);
    return 0;
}
