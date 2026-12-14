#ifndef VOCABULARY_TRAINER_PRESENTATION_CONSOLEINPUT_H
#define VOCABULARY_TRAINER_PRESENTATION_CONSOLEINPUT_H

#include <cstddef>
#include <iostream>
#include <optional>
#include <string>

// Reading user input. Works on any stream so it can be tested without a console.
// All menu input is read line by line, so no line break is ever left behind.

// Removes leading and trailing whitespace.
std::string trimmed(const std::string& text);

// Parses a whole (trimmed) text as a non-negative number. Anything else returns nothing.
std::optional<int> parseNumber(const std::string& text);

// A choice number 1..count (surrounding spaces ignored); anything else returns nothing.
std::optional<std::size_t> parseChoice(const std::string& text, std::size_t count);

// Reads one menu line, trimmed. Returns nothing when the input has ended.
std::optional<std::string> readMenuText(std::istream& in);

// Reads the rest of the current line (without the line break), untrimmed.
// Returns nothing when the input has ended.
std::optional<std::string> readInputLine(std::istream& in);

#endif // VOCABULARY_TRAINER_PRESENTATION_CONSOLEINPUT_H
