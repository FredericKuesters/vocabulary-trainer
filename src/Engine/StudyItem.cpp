#include "Engine/StudyItem.h"

#include "Engine/GapText.h"

std::string questionLanguageOf(Direction direction, const std::string& target, const std::string& native) {
    return direction == Direction::TargetToNative ? target : native;
}

std::string answerLanguageOf(Direction direction, const std::string& target, const std::string& native) {
    return direction == Direction::TargetToNative ? native : target;
}

std::string directionKey(const std::string& target, const std::string& native, Direction direction) {
    return direction == Direction::TargetToNative ? target + "_" + native : native + "_" + target;
}

StudyItem studyItemFromMyWord(const MyWord& word, Direction direction, const std::string& target,
                              const std::string& native) {
    const bool targetFirst = direction == Direction::TargetToNative;
    StudyItem item;
    item.id = word.id;
    item.question = targetFirst ? word.targetWord : word.nativeWord;
    item.answer = targetFirst ? word.nativeWord : word.targetWord;
    item.hint = word.hint;
    item.questionExample = targetFirst ? word.targetExample : word.nativeExample;
    item.answerExample = targetFirst ? word.nativeExample : word.targetExample;
    item.questionLanguage = questionLanguageOf(direction, target, native);
    item.answerLanguage = answerLanguageOf(direction, target, native);
    return item;
}

StudyItem studyItemFromTerms(const Term& targetTerm, const Term& nativeTerm, Direction direction,
                             const std::string& target, const std::string& native) {
    const bool targetFirst = direction == Direction::TargetToNative;
    const Term& asked = targetFirst ? targetTerm : nativeTerm;
    const Term& expected = targetFirst ? nativeTerm : targetTerm;
    StudyItem item;
    item.id = targetTerm.id;
    item.question = asked.word;
    item.questionContext = asked.context;
    item.answer = expected.word;
    item.hint = expected.hint;
    item.questionExample = displayText(asked.exampleSentence);  // gap marks {…} are not shown here
    item.answerExample = displayText(expected.exampleSentence);
    item.questionLanguage = questionLanguageOf(direction, target, native);
    item.answerLanguage = answerLanguageOf(direction, target, native);
    return item;
}
