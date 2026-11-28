#include "Storage/MyWordsStore.h"

#include "Storage/MyWordsFile.h"
#include "Storage/ProgressFile.h"

namespace {

constexpr Direction kDirections[] = {Direction::TargetToNative, Direction::NativeToTarget};

} // namespace

ProgressMap& MyWordsData::progressFor(Direction direction) {
    return direction == Direction::TargetToNative ? targetToNative : nativeToTarget;
}

const ProgressMap& MyWordsData::progressFor(Direction direction) const {
    return direction == Direction::TargetToNative ? targetToNative : nativeToTarget;
}

MyWordsLoad loadMyWordsData(const std::filesystem::path& root, const std::string& target, const std::string& native) {
    MyWordsLoad load;
    load.data.targetLanguage = target;
    load.data.nativeLanguage = native;

    const MyWordsLoadResult words = loadMyWordsFile(myWordsFilePath(root, target, native), target, native);
    if (words.ok) {
        load.data.words = words.words;
    } else {
        load.errors.push_back(words.error);
    }

    for (Direction direction : kDirections) {
        const ProgressLoadResult progress = loadProgressFile(progressFilePath(root, directionKey(target, native, direction)));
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
    return saveMyWordsFile(myWordsFilePath(root, data.targetLanguage, data.nativeLanguage), data.targetLanguage,
                           data.nativeLanguage, data.words);
}

bool saveMyWordsProgress(const std::filesystem::path& root, const MyWordsData& data, Direction direction) {
    const std::filesystem::path path =
        progressFilePath(root, directionKey(data.targetLanguage, data.nativeLanguage, direction));
    return saveProgressFile(path, data.progressFor(direction));
}
