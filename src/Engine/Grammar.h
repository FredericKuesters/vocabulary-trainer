#ifndef VOCABULARY_TRAINER_ENGINE_GRAMMAR_H
#define VOCABULARY_TRAINER_ENGINE_GRAMMAR_H

#include <optional>
#include <string>
#include <vector>

// Grammar packs of a target language. Pure data and logic, no I/O.
//
// A pack belongs to one chapter (level + topic) and has a number (`order`) inside that chapter:
// pack n of a chapter is unlocked when every word of the chapter is out of box n - 1.
// It explains one rule (German text) and holds exercises in four stages.

enum class GrammarStage {
    Example,    // shown with the rule: target sentence (gaps mark the grammar point) and translation
    Recognize,  // choose the right form: one gap, `choices` lists the options
    Complete,   // type the missing forms: one or more gaps, `cue` may help (e.g. "hablar")
    Apply,      // translate a native sentence into the target language; `answer` holds the solutions
};

struct GrammarExercise {
    std::string id;                    // "<rule>_<NNNN>", e.g. "ser_estar_0001"
    GrammarStage stage = GrammarStage::Example;
    std::string prompt;                // target sentence with gaps {…}; for Apply the native sentence
    std::string cue;                   // optional help shown with the prompt
    std::vector<std::string> choices;  // Recognize only
    std::string answer;                // Example: translation; Apply: solutions separated by " | "
};

struct GrammarPack {
    std::string level;       // "A1"
    std::string folder;      // "02_ser_estar"
    std::string title;       // "ser und estar"
    std::string chapter;     // topic of the chapter it belongs to, e.g. "people"
    int order = 1;           // pack number inside the chapter (1-6)
    std::string rule;        // the rule in 2-3 sentences (native language)
    std::string mistake;     // a typical mistake of native speakers
    std::string correction;  // the right form and why
    std::vector<GrammarExercise> exercises;  // in file order
};

inline constexpr int kMaxGrammarOrder = 6;  // pack 6 needs every word out of box 5

// "example", "recognize", "complete", "apply" -> stage; anything else -> nothing.
std::optional<GrammarStage> parseGrammarStage(const std::string& text);

// The name used in the data files.
std::string grammarStageName(GrammarStage stage);

#endif // VOCABULARY_TRAINER_ENGINE_GRAMMAR_H
