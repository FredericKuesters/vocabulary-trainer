#ifndef VOCABULARY_TRAINER_PRESENTATION_NAVIGATION_H
#define VOCABULARY_TRAINER_PRESENTATION_NAVIGATION_H

#include <iostream>
#include <optional>
#include <string>

// Menu shortcuts that work the same in every menu: jump straight to another place instead of
// going back step by step. Forms and yes/no questions do not use them.

enum class Jump {
    None,      // no jump: the menu handles a number itself
    Quit,      // q: end the program
    MainMenu,  // m: main menu
    Level,     // l: chapter list of the current level
    Chapter,   // c: menu of the current chapter
};

// One answer to a menu: either a number (jump == None) or a jump.
struct MenuChoice {
    Jump jump = Jump::None;
    int number = 0;  // only valid when jump == None
};

// Reads a shortcut: one letter q, m, l or c (any case, surrounding spaces ignored).
// Anything else returns nothing.
std::optional<Jump> parseJump(const std::string& text);

// During a quiz a single letter could be an answer, so shortcuts need this prefix ("/q").
inline constexpr char kQuizPrefix = '/';

// Reads a quiz shortcut: "/q", "/m", "/l" or "/c" (any case, surrounding spaces ignored).
// Anything else (also a plain "q") returns nothing.
std::optional<Jump> parseQuizJump(const std::string& text);

// The line shown at the end of every menu, e.g. "[q] Quit  [m] Main menu  [l] Level  [c] Chapter".
// With a prefix (quiz): "[/q] Quit  [/m] Main menu  ...".
std::string jumpBar(const std::string& prefix = "");

// Reads menu lines until one is a number or a shortcut. Every invalid line prints an error to
// `out` and asks again. The end of input (e.g. Ctrl+D) counts as Jump::Quit.
MenuChoice readMenuChoice(std::istream& in, std::ostream& out = std::cout);

#endif // VOCABULARY_TRAINER_PRESENTATION_NAVIGATION_H
