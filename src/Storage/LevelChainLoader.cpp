#include "Storage/LevelChainLoader.h"

#include "Storage/WordListFiles.h"

namespace {

std::vector<TopicTerms> topicsOf(const LevelLoadResult& level) {
    std::vector<TopicTerms> topics;
    for (const Chapter& chapter : level.chapters) {
        topics.push_back(TopicTerms{chapter.topic, chapter.terms});
    }
    return topics;
}

void appendErrors(std::vector<std::string>& errors, const LevelLoadResult& level) {
    errors.insert(errors.end(), level.errors.begin(), level.errors.end());
}

} // namespace

LevelChainLoad loadLevelChain(const std::filesystem::path& dataRoot, const std::string& target,
                              const std::string& native) {
    LevelChainLoad load;
    for (const std::string& level : availableLevels(dataRoot, native)) {
        const LevelLoadResult master = loadLevel(dataRoot, native, level);
        const LevelLoadResult translation = loadLevel(dataRoot, target, level);
        appendErrors(load.errors, master);
        appendErrors(load.errors, translation);
        for (LevelChapter& chapter : pairChapters(level, topicsOf(master), topicsOf(translation))) {
            load.chain.push_back(std::move(chapter));
        }
    }
    return load;
}
