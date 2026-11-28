#include "Engine/Collisions.h"

#include "Engine/AnswerCheck.h"

#include <algorithm>
#include <set>
#include <string>

namespace {

std::set<std::string> questionForms(const StudyItem& item, const LanguageProfile& language) {
    std::set<std::string> forms;
    for (const std::string& alternative : splitAlternatives(item.question)) {
        forms.insert(comparisonForm(alternative, language));
    }
    return forms;
}

bool overlaps(const std::set<std::string>& a, const std::set<std::string>& b) {
    return std::any_of(a.begin(), a.end(), [&b](const std::string& form) { return b.count(form) > 0; });
}

bool contains(const std::vector<std::string>& list, const std::string& value) {
    return std::find(list.begin(), list.end(), value) != list.end();
}

} // namespace

bool sameQuestion(const StudyItem& a, const StudyItem& b, const LanguageProfile& questionLanguage) {
    return a.questionContext == b.questionContext &&
           overlaps(questionForms(a, questionLanguage), questionForms(b, questionLanguage));
}

void attachCollidingAnswers(std::vector<StudyItem>& asked, const std::vector<StudyItem>& pool,
                            const LanguageProfile& questionLanguage) {
    for (StudyItem& item : asked) {
        item.otherAnswers.clear();
        for (const StudyItem& other : pool) {
            const bool sameCard = other.id == item.id;
            if (sameCard || other.answer == item.answer || contains(item.otherAnswers, other.answer)) continue;
            if (sameQuestion(item, other, questionLanguage)) {
                item.otherAnswers.push_back(other.answer);
            }
        }
    }
}
