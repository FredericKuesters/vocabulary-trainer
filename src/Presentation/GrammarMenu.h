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

// The grammar packs of one chapter: list, reading a pack and practising it. A pack appears in the
// chapter computed from its words (GrammarQuiz.h).

// Menu line of the chapter menu, e.g. "Grammar (2 packs)" or "Grammar (no packs yet)".
std::string grammarMenuLabel(const LevelData& data, std::size_t position);

// All packs that are unlocked now, as "<level>/<folder>" keys (to find newly unlocked ones).
std::vector<std::string> unlockedPackKeys(const LevelData& data);

// The reward message for packs that are unlocked now but not in `before` (keys as above).
// `chapterTitles[i]` names chain position i + 1, e.g. "A1 - 11 Home".
void announceNewPacks(const LevelData& data, const std::vector<std::string>& before,
                      const std::vector<std::string>& chapterTitles, std::ostream& out);

// Pack list of the chapter at chain position `position`; `title` is e.g. "A1 - 11 Home".
// Returns Jump::None for "back" (0); every other jump goes to the caller. Progress is saved
// after every round.
Jump runGrammarMenu(AppSession& session, LevelData& data, std::size_t position, const std::string& title,
                    std::mt19937& random, std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_GRAMMARMENU_H
