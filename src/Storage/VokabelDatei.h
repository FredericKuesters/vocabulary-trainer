#ifndef VOKABEL_TRAINER_STORAGE_VOKABELDATEI_H
#define VOKABEL_TRAINER_STORAGE_VOKABELDATEI_H

#include "Engine/Vokabel.h"

#include <filesystem>
#include <string>
#include <vector>

// Dateizugriff für das alte Format: Fremdwort#Übersetzung#Tipp#Fach#Beispielsatz
// Keine Konsolenausgabe – Meldungen erzeugt die Präsentationsschicht.

inline const std::string kKeinBeispielsatz = "Kein Beispielsatz vorhanden.";

// Zerlegt eine Zeile von rechts nach links. Zeilen mit nur 4 Feldern bekommen
// kKeinBeispielsatz. Ein ungültiges Fach wird zu Fach 1.
Vokabel parseVokabelZeile(std::string zeile);

// Erzeugt eine Zeile ohne Zeilenumbruch.
std::string formatiereVokabelZeile(const Vokabel& vokabel);

// Ersetzt den Inhalt von `liste` durch die Datei. Leere Zeilen werden übersprungen.
// Gibt false zurück (und lässt `liste` unverändert), wenn die Datei fehlt.
bool ladeVokabelDatei(const std::string& dateiname, std::vector<Vokabel>& liste);

// Überschreibt die Datei vollständig. Gibt false zurück, wenn sie nicht geöffnet werden kann.
bool speichereVokabelDatei(const std::vector<Vokabel>& liste, const std::string& dateiname);

// Dateinamen aller *.txt-Dateien im Ordner außer CMakeCache.txt (Reihenfolge des Dateisystems).
std::vector<std::string> findeSprachDateien(const std::filesystem::path& ordner);

// Legt eine leere Datei an (überschreibt eine vorhandene).
bool erstelleLeereSprachDatei(const std::string& dateiname);

#endif // VOKABEL_TRAINER_STORAGE_VOKABELDATEI_H
