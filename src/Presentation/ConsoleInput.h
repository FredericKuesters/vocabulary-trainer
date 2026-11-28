#ifndef VOCABULARY_TRAINER_PRESENTATION_CONSOLEINPUT_H
#define VOCABULARY_TRAINER_PRESENTATION_CONSOLEINPUT_H

#include "Engine/Card.h"

#include <istream>
#include <ostream>
#include <string>

// Reading user input. Works on any stream so it can be tested without a console.

// Reads one number with operator>> and discards the rest of that line.
// Returns 0 if no number could be read.
int readMenuNumber(std::istream& in);

// Reads one whitespace-separated word.
std::string readToken(std::istream& in);

// Reads the rest of the current line (without the line break).
std::string readLine(std::istream& in);

// Skips everything up to and including the next line break.
void discardRestOfLine(std::istream& in);

// Asks for the fields of a new card (one line each) and returns it in box 1.
Card readNewCard(std::istream& in, std::ostream& out);

#endif // VOCABULARY_TRAINER_PRESENTATION_CONSOLEINPUT_H
