#include "Engine/Leitner.h"

#include <algorithm>

bool istRichtigeAntwort(const Vokabel& vokabel, const std::string& eingabe) {
    return eingabe == vokabel.Übersetzung;
}

void wendeAntwortAn(Vokabel& vokabel, bool richtig) {
    if (!richtig) {
        vokabel.fach = kStartFach;
        return;
    }
    if (vokabel.fach < kHoechstesFach) {
        ++vokabel.fach;
    }
}

std::vector<std::size_t> indizesImFach(const std::vector<Vokabel>& liste, int fach) {
    std::vector<std::size_t> indizes;
    for (std::size_t i = 0; i < liste.size(); ++i) {
        if (liste[i].fach == fach) {
            indizes.push_back(i);
        }
    }
    return indizes;
}

std::vector<std::size_t> sucheVokabeln(const std::vector<Vokabel>& liste, const std::string& begriff) {
    std::vector<std::size_t> treffer;
    for (std::size_t i = 0; i < liste.size(); ++i) {
        const bool imFremdwort = liste[i].Fremdwort.find(begriff) != std::string::npos;
        const bool inUebersetzung = liste[i].Übersetzung.find(begriff) != std::string::npos;
        if (imFremdwort || inUebersetzung) {
            treffer.push_back(i);
        }
    }
    return treffer;
}

void mischeVokabeln(std::vector<Vokabel>& liste, std::mt19937& zufall) {
    std::shuffle(liste.begin(), liste.end(), zufall);
}
