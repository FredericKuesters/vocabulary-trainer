#ifndef VOCABULARY_TRAINER_PRESENTATION_CONSOLEINPUT_H
#define VOCABULARY_TRAINER_PRESENTATION_CONSOLEINPUT_H

#include "Engine/Card.h"

#include <iostream>
#include <optional>
#include <string>

// Reading user input. Works on any stream so it can be tested without a console.
// All menu input is read line by line, so no line break is ever left behind.

// Returned by readMenuNumber when the input has ended (e.g. Ctrl+D). Menus treat it as "back/quit".
inline constexpr int kInputClosed = -1;

// Removes leading and trailing whitespace.
std::string trimmed(const std::string& text);

// Parses a whole (trimmed) text as a non-negative number. Anything else returns nothing.
std::optional<int> parseNumber(const std::string& text);

// Reads one menu line, trimmed. Returns nothing when the input has ended.
std::optional<std::string> readMenuText(std::istream& in);

// Reads menu lines until one is a valid number. Every invalid line prints an error to `out`
// and asks again. Returns kInputClosed when the input has ended.
int readMenuNumber(std::istream& in, std::ostream& out = std::cout);

// Reads the rest of the current line (without the line break), untrimmed.
// Returns nothing when the input has ended.
std::optional<std::string> readInputLine(std::istream& in);

// Asks for the fields of a new card (one line each) and returns it in box 1.
// Returns nothing if the input ends before all fields are entered.
std::optional<Card> readNewCard(std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_CONSOLEINPUT_H
