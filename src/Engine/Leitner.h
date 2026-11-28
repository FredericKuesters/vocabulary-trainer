#ifndef VOKABEL_TRAINER_ENGINE_LEITNER_H
#define VOKABEL_TRAINER_ENGINE_LEITNER_H

#include "Engine/Vokabel.h"

#include <cstddef>
#include <random>
#include <string>
#include <vector>

// Reine Lernlogik: keine Konsolenausgabe, kein Dateizugriff.

constexpr int kStartFach = 1;
constexpr int kHoechstesFach = 6;

// Exakter Vergleich der Eingabe mit der Übersetzung.
bool istRichtigeAntwort(const Vokabel& vokabel, const std::string& eingabe);

// Richtig: ein Fach höher (maximal kHoechstesFach). Falsch: zurück auf kStartFach.
void wendeAntwortAn(Vokabel& vokabel, bool richtig);

// Positionen aller Vokabeln, die im angegebenen Fach liegen.
std::vector<std::size_t> indizesImFach(const std::vector<Vokabel>& liste, int fach);

// Positionen aller Vokabeln, deren Fremdwort oder Übersetzung den Begriff enthält.
std::vector<std::size_t> sucheVokabeln(const std::vector<Vokabel>& liste, const std::string& begriff);

// Mischt die Liste in zufälliger Reihenfolge.
void mischeVokabeln(std::vector<Vokabel>& liste, std::mt19937& zufall);

#endif // VOKABEL_TRAINER_ENGINE_LEITNER_H
