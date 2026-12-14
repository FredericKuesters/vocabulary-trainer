#ifndef VOCABULARY_TRAINER_ENGINE_STUDYITEM_H
#define VOCABULARY_TRAINER_ENGINE_STUDYITEM_H

#include "Engine/MyWords.h"

#include <string>
#include <vector>

// What one quiz question needs, independent of where the word comes from
// (master word lists in data/ or My Words). Pure logic, no I/O. Languages are language codes.

enum class Direction {
    TargetToNative,  // e.g. es -> de: show the target word, answer in the native language
    NativeToTarget,  // e.g. de -> es
};

// One entry of a word list file data/<lang>/<level>/<NN_topic>.tsv.
struct Term {
    std::string id;
    std::string word;
    std::string hint;
    std::string exampleSentence;  // target languages: may hold gap marks, e.g. "{Soy} profesora." (GapText.h)
    std::string context;  // only for meaning pairs, e.g. "dauerhaft"; shown with the question
    std::vector<std::string> extraGapSentences;  // target languages: more gap sentences from gaps/ (may be empty)
};

struct StudyItem {
    std::string id;
    std::string question;         // word shown to the learner
    std::string questionContext;  // meaning note shown with the question, e.g. "dauerhaft" (may be empty)
    std::string answer;           // expected answer (may hold " | " alternatives)
    std::string hint;
    std::string questionExample;  // shown before answering (may be empty)
    std::string answerExample;    // shown after answering (may be empty)
    std::string questionLanguage; // language code of the question
    std::string answerLanguage;   // language code whose profile checks the answer
    // Answers of other cards that ask the same question (collisions, e.g. "el tiempo" ->
    // das Wetter / die Zeit). They also count as correct; progress goes to this card's ID.
    std::vector<std::string> otherAnswers;
};

// Code of the language the question is shown in.
std::string questionLanguageOf(Direction direction, const std::string& target, const std::string& native);

// Code of the language the learner answers in.
std::string answerLanguageOf(Direction direction, const std::string& target, const std::string& native);

// Progress file key "<from>_<to>": ("es", "de", TargetToNative) -> "es_de", NativeToTarget -> "de_es".
std::string directionKey(const std::string& target, const std::string& native, Direction direction);

// Question/answer for a My Words entry.
StudyItem studyItemFromMyWord(const MyWord& word, Direction direction, const std::string& target,
                              const std::string& native);

// Question/answer for a master list entry (same ID in both languages).
// Example sentences are shown without gap marks.
// The hint comes from the entry of the answer language, because it helps to find that answer.
StudyItem studyItemFromTerms(const Term& targetTerm, const Term& nativeTerm, Direction direction,
                             const std::string& target, const std::string& native);

#endif // VOCABULARY_TRAINER_ENGINE_STUDYITEM_H
