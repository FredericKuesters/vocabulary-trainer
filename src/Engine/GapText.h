#ifndef VOCABULARY_TRAINER_ENGINE_GAPTEXT_H
#define VOCABULARY_TRAINER_ENGINE_GAPTEXT_H

#include <cstddef>
#include <string>
#include <vector>

// Gap marks in a text: "{Soy} profesora." marks "Soy" as the gap. Pure logic, no I/O.
//
// Format (shared by vocabulary gap texts and later grammar packs):
// - A gap is written in curly braces and holds the expected text: "{Soy} profesora."
// - Equivalent answers are separated by "|" (written " | "): "{Echo de menos | Extraño} a mi familia."
//   The first one is the main form; it is used when the text is shown without gaps.
// - A gap may cover a part of a word, e.g. a verb ending: "Nosotros habl{amos} español."
// - A text may hold several gaps (grammar packs); word list examples use exactly one.
// - Braces are reserved: no nesting, no empty gap, no empty answer, no "}" without "{".

struct GapSegment {
    bool isGap = false;
    std::string text;                  // plain text, or for a gap its main form (first answer)
    std::vector<std::string> answers;  // only for a gap: all accepted answers, trimmed
};

struct GapText {
    std::vector<GapSegment> segments;  // in reading order
};

struct GapParseResult {
    bool ok = false;
    GapText text;
    std::string error;  // set when !ok, e.g. "'{' at position 4 is never closed"
};

// Splits a text into plain parts and gaps. A text without braces is one plain segment.
GapParseResult parseGapText(const std::string& raw);

// Number of gaps in the text.
std::size_t gapCount(const GapText& text);

// The text with every gap filled with its main form: "{Soy} profesora." -> "Soy profesora."
std::string filledText(const GapText& text);

// The text with every gap replaced by `blank`: "{Soy} profesora." -> "___ profesora."
std::string blankedText(const GapText& text, const std::string& blank = "___");

// The text as a learner sees it outside a gap exercise: gaps filled with their main form.
// A text with broken gap marks is returned unchanged (the data validator reports it).
std::string displayText(const std::string& raw);

#endif // VOCABULARY_TRAINER_ENGINE_GAPTEXT_H
