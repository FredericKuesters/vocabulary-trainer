#ifndef VOCABULARY_TRAINER_PRESENTATION_GRAMMARMENU_H
#define VOCABULARY_TRAINER_PRESENTATION_GRAMMARMENU_H

#include "Presentation/App.h"
#include "Presentation/Navigation.h"
#include "Storage/LevelStore.h"

#include <cstddef>
#include <istream>
#include <ostream>
#include <random>
#include <string>
#include <vector>

// The grammar packs of one chapter: list, reading a pack and practising it.

// Menu line of the chapter menu, e.g. "Grammar (2 packs)" or "Grammar (no packs yet)".
std::string grammarMenuLabel(const LevelData& data, const LevelChapter& chapter);

// Titles of the packs of `chapter` that are unlocked now (for "unlocked!" messages).
std::vector<std::string> unlockedPackTitles(const LevelData& data, const LevelChapter& chapter);

// Pack list of the chapter (chain position `position`); `title` is e.g. "A1 - 02 People".
// Returns Jump::None for "back" (0); every other jump goes to the caller. Progress is saved
// after every round.
Jump runGrammarMenu(AppSession& session, LevelData& data, std::size_t position, const std::string& title,
                    std::mt19937& random, std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_GRAMMARMENU_H
