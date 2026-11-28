#ifndef VOKABEL_TRAINER_PRESENTATION_KONSOLENUI_H
#define VOKABEL_TRAINER_PRESENTATION_KONSOLENUI_H

#include "Engine/Vokabel.h"

#include <cstddef>
#include <string>
#include <vector>

// Konsolen-Oberfläche. Greift nur über Engine/ und Storage/ auf Logik und Dateien zu.

void VokabelnLaden(std::vector<Vokabel>& liste, const std::string& dateiname);
void VokabelnSpeichern(const std::vector<Vokabel>& liste, const std::string& dateiname);

void VokabelEingeben(std::vector<Vokabel>& liste, const std::string& aktuelleSprachDatei);
void VokabelnLernen(std::vector<Vokabel>& liste, const std::string& aktuelleSprachDatei);
int VokabelnKorrigieren(std::vector<Vokabel>& liste, std::size_t gewählterIndex, const std::string& aktuelleSprachDatei);
void VokabelnFinden(std::vector<Vokabel>& liste, const std::string& aktuelleSprachDatei);
void SpracheWechselnMenü(std::string& aktuelleSprachDatei, std::vector<Vokabel>& liste);
void zeigeMenü(std::vector<Vokabel>& vokabelliste, std::string& aktuelleSprachDatei);

#endif // VOKABEL_TRAINER_PRESENTATION_KONSOLENUI_H
