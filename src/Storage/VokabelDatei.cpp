#include "Storage/VokabelDatei.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace {

constexpr char kTrenner = '#';

// Schneidet das Feld rechts der letzten Raute ab. Ohne Raute bleibt alles unverändert.
bool schneideLetztesFeld(std::string& zeile, std::string& feld) {
    const std::size_t position = zeile.rfind(kTrenner);
    if (position == std::string::npos) {
        return false;
    }
    feld = zeile.substr(position + 1);
    zeile = zeile.substr(0, position);
    return true;
}

int parseFach(const std::string& text) {
    try {
        return std::stoi(text);
    } catch (const std::exception&) {
        return 1;
    }
}

} // namespace

Vokabel parseVokabelZeile(std::string zeile) {
    Vokabel vokabel;

    // Alte Zeilen mit 4 Feldern bekommen einen Platzhalter-Satz.
    if (std::count(zeile.begin(), zeile.end(), kTrenner) == 3) {
        zeile += kTrenner + kKeinBeispielsatz;
    }

    schneideLetztesFeld(zeile, vokabel.beispielsatz);

    std::string fachText;
    if (schneideLetztesFeld(zeile, fachText)) {
        vokabel.fach = parseFach(fachText);
    }

    schneideLetztesFeld(zeile, vokabel.Tipp);

    // Rest: Fremdwort#Übersetzung
    if (schneideLetztesFeld(zeile, vokabel.Übersetzung)) {
        vokabel.Fremdwort = zeile;
    }
    return vokabel;
}

std::string formatiereVokabelZeile(const Vokabel& vokabel) {
    return vokabel.Fremdwort + kTrenner + vokabel.Übersetzung + kTrenner + vokabel.Tipp + kTrenner +
           std::to_string(vokabel.fach) + kTrenner + vokabel.beispielsatz;
}

bool ladeVokabelDatei(const std::string& dateiname, std::vector<Vokabel>& liste) {
    std::ifstream datei(dateiname);
    if (!datei.is_open()) {
        return false;
    }
    liste.clear();
    std::string zeile;
    while (std::getline(datei, zeile)) {
        if (!zeile.empty()) {
            liste.push_back(parseVokabelZeile(zeile));
        }
    }
    return true;
}

bool speichereVokabelDatei(const std::vector<Vokabel>& liste, const std::string& dateiname) {
    std::ofstream datei(dateiname);
    if (!datei.is_open()) {
        return false;
    }
    for (const auto& vokabel : liste) {
        datei << formatiereVokabelZeile(vokabel) << "\n";
    }
    return true;
}

std::vector<std::string> findeSprachDateien(const std::filesystem::path& ordner) {
    std::vector<std::string> dateien;
    for (const auto& eintrag : std::filesystem::directory_iterator(ordner)) {
        const auto& pfad = eintrag.path();
        if (eintrag.is_regular_file() && pfad.extension() == ".txt" && pfad.stem() != "CMakeCache") {
            dateien.push_back(pfad.filename().string());
        }
    }
    return dateien;
}

bool erstelleLeereSprachDatei(const std::string& dateiname) {
    std::ofstream datei(dateiname);
    return datei.is_open();
}
