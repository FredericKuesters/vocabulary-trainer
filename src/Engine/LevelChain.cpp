#include "Engine/LevelChain.h"

#include <map>

namespace {

const TopicTerms* findTopic(const std::vector<TopicTerms>& chapters, const std::string& topic) {
    for (const TopicTerms& chapter : chapters) {
        if (chapter.topic == topic) return &chapter;
    }
    return nullptr;
}

std::map<std::string, const Term*> byId(const std::vector<Term>& terms) {
    std::map<std::string, const Term*> index;
    for (const Term& term : terms) index.emplace(term.id, &term);
    return index;
}

} // namespace

std::vector<std::string> LevelChapter::ids() const {
    std::vector<std::string> result;
    for (const Term& term : nativeTerms) result.push_back(term.id);
    return result;
}

std::vector<LevelChapter> pairChapters(const std::string& level, const std::vector<TopicTerms>& native,
                                       const std::vector<TopicTerms>& target) {
    std::vector<LevelChapter> chapters;
    for (const TopicTerms& master : native) {
        const TopicTerms* translation = findTopic(target, master.topic);
        if (translation == nullptr) continue;
        const auto translated = byId(translation->terms);
        LevelChapter chapter{level, master.topic, {}, {}};
        for (const Term& term : master.terms) {
            const auto match = translated.find(term.id);
            if (match == translated.end()) continue;
            chapter.targetTerms.push_back(*match->second);
            chapter.nativeTerms.push_back(term);
        }
        if (!chapter.nativeTerms.empty()) chapters.push_back(std::move(chapter));
    }
    return chapters;
}

std::vector<StudyItem> chapterItems(const LevelChapter& chapter, Direction direction, const std::string& target,
                                    const std::string& native) {
    std::vector<StudyItem> items;
    for (std::size_t i = 0; i < chapter.nativeTerms.size(); ++i) {
        items.push_back(studyItemFromTerms(chapter.targetTerms[i], chapter.nativeTerms[i], direction, target, native));
    }
    return items;
}
