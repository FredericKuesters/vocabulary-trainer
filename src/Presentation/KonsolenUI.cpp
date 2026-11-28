#include "Presentation/KonsolenUI.h"

#include "Engine/Leitner.h"
#include "Storage/VokabelDatei.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>

namespace {

// Rückgabewerte von VokabelnKorrigieren (Werte wie im ursprünglichen Programm).
constexpr int kZurueckZumHauptmenue = 4;
constexpr int kZurueckZumVerzeichnis = 5;
constexpr std::size_t kSeitenGroesse = 20;

void leereEingabezeile() {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

std::string sprachName(const std::string& dateiname) {
    return dateiname.substr(0, dateiname.find('.'));
}

// ---------- Lernen ----------

// Fragt so lange nach, bis keine Tipp-Anfrage ("?") mehr kommt.
std::string frageVokabelAb(const Vokabel& v) {
    std::string eingabe;
    while (true) {
        std::cout << "\nWas bedeutet das Wort: " << v.Fremdwort << "?\n";
        std::cout << "Deine Antwort (Deutsch) [Oder geben Sie ? ein für einen Tipp]: ";
        std::getline(std::cin, eingabe);
        if (eingabe != "?") {
            return eingabe;
        }
        std::cout << "\n [? Hilfe ?]\n";
        std::cout << "Bedeutung/Definition: " << v.Tipp << "\n";
    }
}

void zeigeErgebnis(const Vokabel& v, bool richtig) {
    if (richtig) {
        std::cout << "Richtig! Gut gemacht!\n";
        if (!v.beispielsatz.empty()) {
            std::cout << "Beispielsatz: " << v.beispielsatz << "\n";
        }
    } else {
        std::cout << "Leider falsch. Die richtige Antwort ist: " << v.Übersetzung << "\n";
    }
}

// ---------- Korrigieren ----------

void bearbeiteFeld(std::string& feld, const std::string& frage, const std::string& meldung) {
    std::cout << frage << " (aktuell: " << feld << "):\n";
    std::getline(std::cin, feld);
    std::cout << "[Info] " << meldung << "\n";
}

void zeigeKorrekturMenue(const Vokabel& v) {
    std::cout << "\n --- Eintrag Bearbeiten ---\n";
    std::cout << "1. Fremdwort   : " << v.Fremdwort << "\n";
    std::cout << "2. Übersetzung : " << v.Übersetzung << "\n";
    std::cout << "3. Tipp         : " << v.Tipp << "\n";
    std::cout << "4. Beispielsatz : " << v.beispielsatz << "\n\n";
    std::cout << "5. Bearbeitung speichern/abbrechen und zurück zum Hauptmenü.\n";
    std::cout << "6. Bearbeitung speichern/abbrechen und zurück zum Verzeichnis.\n";
    std::cout << "Deine Wahl: ";
}

// Führt eine Feld-Änderung aus. Gibt true zurück, wenn ein Feld geändert wurde.
bool fuehreKorrekturAus(Vokabel& v, int wahl) {
    switch (wahl) {
        case 1: bearbeiteFeld(v.Fremdwort, "Neues Fremdwort", "Fremdwort aktualisiert!"); return true;
        case 2: bearbeiteFeld(v.Übersetzung, "Neue Übersetzung", "Übersetzung aktualisiert!"); return true;
        case 3: bearbeiteFeld(v.Tipp, "Neuer Tipp", "Tipp aktualisiert!"); return true;
        case 4: bearbeiteFeld(v.beispielsatz, "Neuer Beispielsatz", "Beispielsatz aktualisiert!"); return true;
        default: std::cout << "[Fehler] Ungültige Wahl!\n"; return false;
    }
}

// ---------- Finden ----------

void zeigeEintrag(std::size_t nummer, const Vokabel& v) {
    std::cout << nummer << ". " << v.Fremdwort << " # " << v.Übersetzung << "\n";
}

// Modus 1: gezielte Wortsuche, danach Auswahl eines Treffers.
void sucheUndKorrigiere(std::vector<Vokabel>& liste, const std::string& aktuelleSprachDatei) {
    std::cout << "Geben Sie das gesuchte Wort (oder einen Teil davon) ein: ";
    std::string suchBegriff;
    std::getline(std::cin, suchBegriff);

    std::cout << "\nGefundene Treffer: \n";
    const std::vector<std::size_t> treffer = sucheVokabeln(liste, suchBegriff);
    for (std::size_t i = 0; i < treffer.size(); ++i) {
        zeigeEintrag(i + 1, liste[treffer[i]]);
    }
    if (treffer.empty()) {
        std::cout << "[Info] Kein Wort mit diesem Suchbegriff gefunden.\n";
        return;
    }

    while (true) {
        std::cout << "\nWelche Nummer aus den Treffern möchten Sie korrigieren? (oder 0 für Abbrechen): ";
        std::string eingabe;
        std::cin >> eingabe;
        if (eingabe == "0") {
            std::cout << "[Info] Suche abgebrochen. Zurück zum Hauptmenü.\n";
            return;
        }
        try {
            const int nummer = std::stoi(eingabe);
            if (nummer >= 1 && static_cast<std::size_t>(nummer) <= treffer.size()) {
                VokabelnKorrigieren(liste, treffer[nummer - 1], aktuelleSprachDatei);
                return; // Beide Rücksprünge (Hauptmenü/Verzeichnis) enden hier.
            }
            std::cout << "[Fehler] Diese Nummer existiert nicht in den Treffern. Bitte versuchen Sie es erneut!\n";
        } catch (const std::exception&) {
            std::cout << "[Fehler] Ungültige Eingabe! Bitte geben Sie eine Nummer ein.\n";
        }
    }
}

void zeigeSeite(const std::vector<Vokabel>& liste, std::size_t start) {
    std::cout << "\n--- Vokabel Liste (Seite " << (start / kSeitenGroesse) + 1 << ") ---\n";
    const std::size_t ende = std::min(start + kSeitenGroesse, liste.size());
    for (std::size_t i = start; i < ende; ++i) {
        zeigeEintrag(i + 1, liste[i]);
    }
}

// Modus 2: seitenweises Blättern. Gibt true zurück, wenn ins Hauptmenü gesprungen werden soll.
bool korrigiereNachNummer(std::vector<Vokabel>& liste, const std::string& eingabe,
                          const std::string& aktuelleSprachDatei) {
    try {
        const int nummer = std::stoi(eingabe);
        if (nummer >= 1 && static_cast<std::size_t>(nummer) <= liste.size()) {
            return VokabelnKorrigieren(liste, nummer - 1, aktuelleSprachDatei) == kZurueckZumHauptmenue;
        }
    } catch (const std::exception&) {
        std::cout << "[Fehler] Ungültige Eingabe!\n";
    }
    return false;
}

void blaettereUndKorrigiere(std::vector<Vokabel>& liste, const std::string& aktuelleSprachDatei) {
    std::size_t start = 0;
    while (true) {
        zeigeSeite(liste, start);
        std::cout << "\n[Optionen]: Tippen Sie die Zahl zum Korrigieren, 'w' für weiter, 'z' für zurück, 'a' für Abbrechen ein: ";
        std::string eingabe;
        std::cin >> eingabe;

        if (eingabe == "w") {
            if (start + kSeitenGroesse < liste.size()) start += kSeitenGroesse;
            else std::cout << "[Info] Sie sind schon auf der letzten Seite.\n";
        } else if (eingabe == "z") {
            if (start >= kSeitenGroesse) start -= kSeitenGroesse;
            else std::cout << "[Info] Sie sind schon auf der ersten Seite.\n";
        } else if (eingabe == "a") {
            return;
        } else if (korrigiereNachNummer(liste, eingabe, aktuelleSprachDatei)) {
            return;
        }
    }
}

// ---------- Sprachen ----------

void wechsleZuSprache(std::string& aktuelleSprachDatei, std::vector<Vokabel>& liste, const std::string& datei) {
    aktuelleSprachDatei = datei;
    std::cout << "Sprache gewechselt zu: " << sprachName(aktuelleSprachDatei) << "\n";
    liste.clear();
    VokabelnLaden(liste, aktuelleSprachDatei);
}

void legeNeueSpracheAn(std::string& aktuelleSprachDatei, std::vector<Vokabel>& liste) {
    std::string neueSprache;
    std::cout << "Wie heißt die neue Sprache?: ";
    std::cin >> neueSprache;

    const std::string neuerDateiName = neueSprache + ".txt";
    erstelleLeereSprachDatei(neuerDateiName);
    std::cout << "Datei " << neuerDateiName << " wurde erfolgreich erstellt!\n";

    aktuelleSprachDatei = neuerDateiName;
    liste.clear();
    std::cout << "Sprache wurde auf die neue, leere Datei gewechselt.\n";
}

void zeigeHauptmenueOptionen(const std::vector<Vokabel>& liste, const std::string& aktuelleSprachDatei) {
    std::cout << "\n--- Hauptmenü ---\n";
    std::cout << "Aktive Sprache :" << sprachName(aktuelleSprachDatei) << "\n";
    std::cout << "Aktuelle Vokabeln im System:" << liste.size() << "\n\n";
    std::cout << "1. Vokabeln eingeben\n";
    std::cout << "2. Vokabeln lernen\n";
    std::cout << "3. Vokabeln korrigieren\n";
    std::cout << "4. Sprachen wechseln\n";
    std::cout << "5. Beenden\n";
    std::cout << "Deine Wahl: ";
}

} // namespace

// ==================== Öffentliche Funktionen ====================

void VokabelnLaden(std::vector<Vokabel>& liste, const std::string& dateiname) {
    if (ladeVokabelDatei(dateiname, liste)) {
        std::cout << "[Info] " << liste.size() << " Vokabeln erfolgreich geladen.\n";
    } else {
        std::cout << "[Info] Keine Vokabeln gefunden. Es wird eine neue erstellt, sobald Sie Vokabeln speichern.\n";
    }
}

void VokabelnSpeichern(const std::vector<Vokabel>& liste, const std::string& dateiname) {
    speichereVokabelDatei(liste, dateiname);
}

void VokabelEingeben(std::vector<Vokabel>& liste, const std::string& aktuelleSprachDatei) {
    Vokabel neueVokabel;
    std::cout << "\n--- Neue Vokabel hinzufügen ---\n";
    std::cout << "Fremdwort eingeben: ";
    std::getline(std::cin, neueVokabel.Fremdwort);
    std::cout << "Deutsche Übersetzung: ";
    std::getline(std::cin, neueVokabel.Übersetzung);
    std::cout << "Grammatik-Tipp: ";
    std::getline(std::cin, neueVokabel.Tipp);
    std::cout << "Einen Beispielsatz eingeben: ";
    std::getline(std::cin, neueVokabel.beispielsatz);
    neueVokabel.fach = kStartFach;

    liste.push_back(neueVokabel);
    VokabelnSpeichern(liste, aktuelleSprachDatei);
    std::cout << "[Erfolg] Vokabel wurde erfolgreich manuell hinzugefügt!\n";
}

void VokabelnLernen(std::vector<Vokabel>& liste, const std::string& aktuelleSprachDatei) {
    if (liste.empty()) {
        std::cout << "[Info] Es sind keine Vokabeln vorhanden. Bitte tragen Sie erst Vokabeln ein (Option 1).\n";
        return;
    }
    leereEingabezeile();

    std::random_device rd;
    std::mt19937 zufall(rd());
    mischeVokabeln(liste, zufall);

    std::cout << "\n--- Vokabeltest startet ---\n";
    int welchesFach = 1;
    std::cout << "Welches Fach möchten Sie lernen? (1-6): ";
    std::cin >> welchesFach;
    leereEingabezeile();

    const std::vector<std::size_t> abfrage = indizesImFach(liste, welchesFach);
    int richtigeAntworten = 0;
    for (std::size_t index : abfrage) {
        Vokabel& v = liste[index];
        const bool richtig = istRichtigeAntwort(v, frageVokabelAb(v));
        zeigeErgebnis(v, richtig);
        wendeAntwortAn(v, richtig);
        if (richtig) ++richtigeAntworten;
    }

    std::cout << "\n--- Vokabeltest beendet ---\n";
    if (abfrage.empty()) {
        std::cout << "[Info] In Fach " << welchesFach << " befinden sich aktuell keine Vokabeln!\n";
        return;
    }
    std::cout << "Du hast " << richtigeAntworten << " von " << abfrage.size() << " Vokabeln gewusst!\n";
    VokabelnSpeichern(liste, aktuelleSprachDatei);
}

int VokabelnKorrigieren(std::vector<Vokabel>& liste, std::size_t gewählterIndex, const std::string& aktuelleSprachDatei) {
    if (gewählterIndex >= liste.size()) {
        return 0;
    }
    leereEingabezeile();
    bool wurdeGeändert = false;

    while (true) {
        zeigeKorrekturMenue(liste[gewählterIndex]);
        int wahl = 0;
        std::cin >> wahl;
        leereEingabezeile();

        if (wahl == 5 || wahl == 6) {
            if (wurdeGeändert) VokabelnSpeichern(liste, aktuelleSprachDatei);
            return wahl == 5 ? kZurueckZumHauptmenue : kZurueckZumVerzeichnis;
        }
        if (fuehreKorrekturAus(liste[gewählterIndex], wahl)) {
            wurdeGeändert = true;
        }
        if (wurdeGeändert) VokabelnSpeichern(liste, aktuelleSprachDatei);
    }
}

void VokabelnFinden(std::vector<Vokabel>& liste, const std::string& aktuelleSprachDatei) {
    if (liste.empty()) {
        std::cout << "[Info] Keine Vokabeln zum Korrigieren vorhanden! Bitte tragen Sie erst Vokabeln ein (Option 1).\n";
        return;
    }
    std::cout << "\n--- Wie möchten Sie die Vokabel finden? ---\n";
    std::cout << "1. Suchen (Gezielte Wortsuche)\n";
    std::cout << "2. Blättern im Verzeichnis (Seitenweise Ansicht)\n";
    std::cout << "Deine Wahl: ";
    int suchWahl;
    std::cin >> suchWahl;
    leereEingabezeile();

    if (suchWahl == 1) sucheUndKorrigiere(liste, aktuelleSprachDatei);
    else if (suchWahl == 2) blaettereUndKorrigiere(liste, aktuelleSprachDatei);
    else std::cout << "[Fehler] Ungültige Option gewählt!\n";
}

void SpracheWechselnMenü(std::string& aktuelleSprachDatei, std::vector<Vokabel>& liste) {
    std::cout << "\n--- Sprachmenü ---\n";
    std::cout << "Verfügbare Sprachen im Ordner :\n";

    const std::vector<std::string> dateien = findeSprachDateien(std::filesystem::current_path());
    for (std::size_t i = 0; i < dateien.size(); ++i) {
        std::cout << i + 1 << ". " << sprachName(dateien[i]) << "\n";
    }
    const int neueSpracheOption = static_cast<int>(dateien.size()) + 1;
    std::cout << neueSpracheOption << ". Neue Sprache hinzufügen\n";
    std::cout << "Wähle eine Option: ";
    int wahl;
    std::cin >> wahl;

    if (wahl >= 1 && wahl < neueSpracheOption) {
        wechsleZuSprache(aktuelleSprachDatei, liste, dateien[wahl - 1]);
    } else if (wahl == neueSpracheOption) {
        legeNeueSpracheAn(aktuelleSprachDatei, liste);
    }
}

void zeigeMenü(std::vector<Vokabel>& vokabelliste, std::string& aktuelleSprachDatei) {
    int auswahl = 0;
    do {
        zeigeHauptmenueOptionen(vokabelliste, aktuelleSprachDatei);
        std::cin >> auswahl;
        switch (auswahl) {
            case 1: VokabelEingeben(vokabelliste, aktuelleSprachDatei); break;
            case 2: VokabelnLernen(vokabelliste, aktuelleSprachDatei); break;
            case 3: VokabelnFinden(vokabelliste, aktuelleSprachDatei); break;
            case 4: SpracheWechselnMenü(aktuelleSprachDatei, vokabelliste); break;
            case 5: std::cout << "[INFO] Du hast `Beenden` gewählt.\n"; break;
            default: std::cout << "[Fehler] Ungültige Eingabe! Bitte erneut versuchen.\n"; break;
        }
    } while (auswahl != 5);
}
