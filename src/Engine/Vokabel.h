#ifndef VOKABEL_TRAINER_ENGINE_VOKABEL_H
#define VOKABEL_TRAINER_ENGINE_VOKABEL_H

#include <string>

// Ein Eintrag im Karteikasten.
struct Vokabel {
    std::string Fremdwort;
    std::string Übersetzung;
    std::string Tipp;
    int fach = 1;               // Leitner-Fach 1-6
    std::string beispielsatz;
};

#endif // VOKABEL_TRAINER_ENGINE_VOKABEL_H
