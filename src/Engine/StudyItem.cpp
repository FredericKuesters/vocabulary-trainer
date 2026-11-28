#include "Engine/StudyItem.h"

std::string directionKey(const std::string& targetLanguage, Direction direction) {
    return direction == Direction::TargetToNative ? targetLanguage + "_de" : "de_" + targetLanguage;
}

StudyItem studyItemFromMyWord(const MyWord& word, Direction direction, AnswerLanguage targetLanguage) {
    const bool targetFirst = direction == Direction::TargetToNative;
    StudyItem item;
    item.id = word.id;
    item.question = targetFirst ? word.targetWord : word.nativeWord;
    item.answer = targetFirst ? word.nativeWord : word.targetWord;
    item.hint = word.hint;
    item.questionExample = targetFirst ? word.targetExample : word.nativeExample;
    item.answerExample = targetFirst ? word.nativeExample : word.targetExample;
    item.answerLanguage = targetFirst ? AnswerLanguage::German : targetLanguage;
    return item;
}

StudyItem studyItemFromTerms(const Term& target, const Term& native, Direction direction,
                             AnswerLanguage targetLanguage) {
    const bool targetFirst = direction == Direction::TargetToNative;
    const Term& asked = targetFirst ? target : native;
    const Term& expected = targetFirst ? native : target;
    StudyItem item;
    item.id = target.id;
    item.question = asked.word;
    item.answer = expected.word;
    item.hint = expected.hint;
    item.questionExample = asked.exampleSentence;
    item.answerExample = expected.exampleSentence;
    item.answerLanguage = targetFirst ? AnswerLanguage::German : targetLanguage;
    return item;
}
