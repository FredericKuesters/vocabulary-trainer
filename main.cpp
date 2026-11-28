#include "Presentation/ConsoleUI.h"

#include <string>
#include <vector>

int main() {
    std::string languageFile = "Spanish.txt";
    std::vector<Card> cards;
    loadCards(cards, languageFile);
    showMainMenu(cards, languageFile);
    return 0;
}
