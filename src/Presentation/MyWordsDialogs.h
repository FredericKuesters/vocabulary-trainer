#ifndef VOCABULARY_TRAINER_PRESENTATION_MYWORDSDIALOGS_H
#define VOCABULARY_TRAINER_PRESENTATION_MYWORDSDIALOGS_H

#include "Engine/MyWords.h"

#include <istream>
#include <optional>
#include <ostream>
#include <string>

// Forms for adding and editing My Words entries. They work on any stream.
// Every field is trimmed; tabs are rejected; both words are required.
// At end of input the dialog is cancelled and nothing is changed.

// Display names of the two languages, e.g. {"Spanish", "German"}.
struct LanguageNames {
    std::string target;
    std::string native;
};

// Asks for all fields of a new word with the given ID.
std::optional<MyWord> readNewMyWord(const std::string& id, const LanguageNames& names,
                                    std::istream& in, std::ostream& out);

enum class FieldEdit {
    Changed,        // the field got a new value
    InvalidChoice,  // choice was not 1-5, nothing changed
    Cancelled,      // input ended, nothing changed
};

// Edits field `choice`: 1 target word, 2 native word, 3 hint, 4 target example, 5 native example.
FieldEdit editMyWordField(MyWord& word, int choice, const LanguageNames& names,
                          std::istream& in, std::ostream& out);

// Asks until the answer is y/yes or n/no (any case). Returns nothing at end of input.
std::optional<bool> askYesNo(const std::string& question, std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_MYWORDSDIALOGS_H
