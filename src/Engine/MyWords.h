#ifndef VOCABULARY_TRAINER_ENGINE_MYWORDS_H
#define VOCABULARY_TRAINER_ENGINE_MYWORDS_H

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// "My Words": the user's own word pairs. Pure logic, no I/O.

struct MyWord {
    std::string id;              // custom_0001, custom_0002, ...
    std::string foreignWord;     // may hold alternatives separated by " | "
    std::string germanWord;
    std::string hint;            // written in German
    std::string foreignExample;  // optional
    std::string germanExample;   // optional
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

#endif // VOCABULARY_TRAINER_ENGINE_MYWORDS_H
