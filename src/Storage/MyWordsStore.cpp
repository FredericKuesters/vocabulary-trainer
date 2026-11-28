#include "Storage/MyWordsStore.h"

#include "Storage/MyWordsFile.h"
#include "Storage/ProgressFile.h"

namespace {

constexpr Direction kDirections[] = {Direction::ForeignToGerman, Direction::GermanToForeign};

} // namespace

ProgressMap& MyWordsData::progressFor(Direction direction) {
    return direction == Direction::ForeignToGerman ? foreignToGerman : germanToForeign;
}

const ProgressMap& MyWordsData::progressFor(Direction direction) const {
    return direction == Direction::ForeignToGerman ? foreignToGerman : germanToForeign;
}

MyWordsLoad loadMyWordsData(const std::filesystem::path& root, const std::string& language) {
    MyWordsLoad load;
    load.data.language = language;

    const MyWordsLoadResult words = loadMyWordsFile(myWordsFilePath(root, language), language);
    if (words.ok) {
        load.data.words = words.words;
    } else {
        load.errors.push_back(words.error);
    }

    for (Direction direction : kDirections) {
        const ProgressLoadResult progress = loadProgressFile(progressFilePath(root, directionKey(language, direction)));
        if (progress.ok) {
            load.data.progressFor(direction) = progress.progress;
        } else {
            load.errors.push_back(progress.error);
        }
    }
    load.ok = load.errors.empty();
    return load;
}

bool saveMyWordsList(const std::filesystem::path& root, const MyWordsData& data) {
    return saveMyWordsFile(myWordsFilePath(root, data.language), data.language, data.words);
}

bool saveMyWordsProgress(const std::filesystem::path& root, const MyWordsData& data, Direction direction) {
    const std::filesystem::path path = progressFilePath(root, directionKey(data.language, direction));
    return saveProgressFile(path, data.progressFor(direction));
}
