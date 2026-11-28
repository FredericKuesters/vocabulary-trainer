#include "Engine/StudyItem.h"

std::string directionKey(const std::string& foreignLanguage, Direction direction) {
    return direction == Direction::ForeignToGerman ? foreignLanguage + "_de" : "de_" + foreignLanguage;
}

StudyItem studyItemFromMyWord(const MyWord& word, Direction direction, AnswerLanguage foreignLanguage) {
    const bool foreignFirst = direction == Direction::ForeignToGerman;
    StudyItem item;
    item.id = word.id;
    item.question = foreignFirst ? word.foreignWord : word.germanWord;
    item.answer = foreignFirst ? word.germanWord : word.foreignWord;
    item.hint = word.hint;
    item.questionExample = foreignFirst ? word.foreignExample : word.germanExample;
    item.answerExample = foreignFirst ? word.germanExample : word.foreignExample;
    item.answerLanguage = foreignFirst ? AnswerLanguage::German : foreignLanguage;
    return item;
}

StudyItem studyItemFromTerms(const Term& foreign, const Term& german, Direction direction,
                             AnswerLanguage foreignLanguage) {
    const bool foreignFirst = direction == Direction::ForeignToGerman;
    const Term& asked = foreignFirst ? foreign : german;
    const Term& expected = foreignFirst ? german : foreign;
    StudyItem item;
    item.id = foreign.id;
    item.question = asked.word;
    item.answer = expected.word;
    item.hint = expected.hint;
    item.questionExample = asked.exampleSentence;
    item.answerExample = expected.exampleSentence;
    item.answerLanguage = foreignFirst ? AnswerLanguage::German : foreignLanguage;
    return item;
}
