#include "Presentation/KonsolenUI.h"

#include <string>
#include <vector>

int main() {
    std::string aktuelleSprachDatei = "Spanisch.txt";
    std::vector<Vokabel> meineVokabeln;
    VokabelnLaden(meineVokabeln, aktuelleSprachDatei);
    zeigeMenü(meineVokabeln, aktuelleSprachDatei);
    return 0;
}
