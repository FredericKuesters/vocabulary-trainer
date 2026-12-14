#ifndef VOCABULARY_TRAINER_ENGINE_GRAMMAR_H
#define VOCABULARY_TRAINER_ENGINE_GRAMMAR_H

#include <optional>
#include <string>
#include <vector>

// Grammar packs of a target language. Pure data and logic, no I/O.
//
// A pack explains one rule (German text), may have a table of forms (e.g. the present tense of
// ser and estar) and holds exercises in four stages. Every example and exercise names the words
// (word list IDs) it uses; they decide where the pack appears and when it unlocks (GrammarQuiz.h).

enum class GrammarStage {
    Example,    // shown with the rule: target sentence (gaps mark the grammar point) and `translation`
    Recognize,  // choose the right form: one gap, `choices` lists the options, `translation` is shown
    Complete,   // type the missing forms: one or more gaps, `cue` may help (e.g. "hablar")
    Apply,      // translate the native `prompt` into the target language; `answer` holds the solutions
};

struct GrammarExercise {
    std::string id;                    // "<rule>_<NNNN>", e.g. "ser_estar_0001"
    GrammarStage stage = GrammarStage::Example;
    std::string prompt;                // target sentence with gaps {…}; for Apply the native sentence
    std::string cue;                   // optional help shown with the prompt
    std::vector<std::string> choices;  // Recognize only
    std::string answer;                // Apply only: solutions separated by " | "
    std::string translation;           // native sentence shown with Example, Recognize and Complete
    std::string explanation;           // short reason shown after the answer, e.g. "tú → eres"
    std::vector<std::string> words;    // word list IDs used in the sentence, e.g. "basic_verbs_0001"
};

// One row of a table of forms: label "tú", forms {"eres", "estás"} (one per column).
struct GrammarFormRow {
    std::string label;
    std::vector<std::string> forms;
};

struct GrammarPack {
    std::string level;       // "A1"
    std::string folder;      // "02_ser_estar"; the number orders the packs of a level
    std::string title;       // "ser und estar"
    std::string rule;        // the rule in 2-3 sentences (native language)
    std::string mistake;     // a typical mistake of native speakers
    std::string correction;  // the right form and why
    std::vector<std::string> keyWords;       // word list IDs the pack is about (optional), e.g. {"basic_verbs_0001"}
    std::vector<std::string> formsHeader;    // column names of the table, e.g. {"ser", "estar"} (may be empty)
    std::vector<GrammarFormRow> forms;       // rows of the table (empty if the pack has none)
    std::vector<GrammarExercise> exercises;  // in file order
};

// The rule name of a pack folder: "02_ser_estar" -> "ser_estar" (IDs are "<rule>_<NNNN>").
std::string packRuleName(const std::string& folder);

// "example", "recognize", "complete", "apply" -> stage; anything else -> nothing.
std::optional<GrammarStage> parseGrammarStage(const std::string& text);

// The name used in the data files.
std::string grammarStageName(GrammarStage stage);

#endif // VOCABULARY_TRAINER_ENGINE_GRAMMAR_H
