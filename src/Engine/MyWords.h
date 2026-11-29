#ifndef VOCABULARY_TRAINER_ENGINE_MYWORDS_H
#define VOCABULARY_TRAINER_ENGINE_MYWORDS_H

#include <cstddef>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "Engine/Progress.h"

// "My Words": the user's own word pairs. Pure logic, no I/O.

struct MyWord {
    std::string id;              // custom_0001, custom_0002, ...
    std::string targetWord;      // word in the target language; may hold " | " alternatives
    std::string nativeWord;      // word in the native language
    std::string hint;            // written in the native language
    std::string targetExample;   // optional
    std::string nativeExample;   // optional
};

inline const std::string kCustomIdPrefix = "custom_";

// Number of a custom ID ("custom_0042" -> 42), or nothing if the ID has another form.
std::optional<int> customIdNumber(const std::string& id);

// Highest existing custom number + 1, written with at least 4 digits (custom_0001 for an empty list).
std::string nextCustomId(const std::vector<MyWord>& words);

// Position of the word with `id`.
std::optional<std::size_t> findMyWord(const std::vector<MyWord>& words, const std::string& id);

// Removes the word with `id`. Returns false if there is none.
bool removeMyWord(std::vector<MyWord>& words, const std::string& id);

// IDs of all words, in list order.
std::vector<std::string> myWordIds(const std::vector<MyWord>& words);

// Positions of the words whose box (in `progress`) equals `box`.
std::vector<std::size_t> myWordsInBox(const std::vector<MyWord>& words, const ProgressMap& progress, int box);

// Positions of the words whose target or native word contains `term` (case-sensitive substring).
// An empty term matches every word.
std::vector<std::size_t> searchMyWords(const std::vector<MyWord>& words, const std::string& term);

// Shuffles positions into random order (for quizzes).
void shufflePositions(std::vector<std::size_t>& positions, std::mt19937& random);

#endif // VOCABULARY_TRAINER_ENGINE_MYWORDS_H
