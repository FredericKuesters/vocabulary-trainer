#ifndef VOCABULARY_TRAINER_ENGINE_STUDYITEM_H
#define VOCABULARY_TRAINER_ENGINE_STUDYITEM_H

#include "Engine/AnswerCheck.h"
#include "Engine/MyWords.h"

#include <string>

// What one quiz question needs, independent of where the word comes from
// (master word lists in data/ or My Words). Pure logic, no I/O.

enum class Direction {
    ForeignToGerman,  // e.g. ES -> DE: show the Spanish word, answer in German
    GermanToForeign,  // e.g. DE -> ES
};

// One entry of a word list file data/<lang>/<level>/<NN_topic>.tsv.
struct Term {
    std::string id;
    std::string word;
    std::string hint;
    std::string exampleSentence;
};

struct StudyItem {
    std::string id;
    std::string question;         // word shown to the learner
    std::string answer;           // expected answer (may hold " | " alternatives)
    std::string hint;
    std::string questionExample;  // shown before answering (may be empty)
    std::string answerExample;    // shown after answering (may be empty)
    AnswerLanguage answerLanguage = AnswerLanguage::German;
};

// Progress file key, e.g. ("es", ForeignToGerman) -> "es_de", ("es", GermanToForeign) -> "de_es".
std::string directionKey(const std::string& foreignLanguage, Direction direction);

// Question/answer for a My Words entry. `foreignLanguage` is used to check foreign answers.
StudyItem studyItemFromMyWord(const MyWord& word, Direction direction, AnswerLanguage foreignLanguage);

// Question/answer for a master list entry (same ID in both languages).
// The hint comes from the entry of the answer language, because it helps to find that answer.
StudyItem studyItemFromTerms(const Term& foreign, const Term& german, Direction direction,
                             AnswerLanguage foreignLanguage);

#endif // VOCABULARY_TRAINER_ENGINE_STUDYITEM_H
