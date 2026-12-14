#include "Storage/LevelStore.h"

#include "Engine/GapQuiz.h"
#include "Engine/LevelProgress.h"
#include "Storage/LevelChainLoader.h"
#include "Storage/ProgressFile.h"
#include "Storage/UnlockFile.h"

namespace {

std::string key(const LevelData& data) {
    return directionKey(data.targetLanguage, data.nativeLanguage, data.direction);
}

// Stored number of unlocked chapters (0 if nothing is stored yet or the chapter is unknown).
std::size_t storedCount(const LevelChain& chain, const UnlockLoadResult& unlock, std::vector<std::string>& warnings) {
    if (!unlock.chapter) return 0;
    const auto position = chapterPosition(chain, *unlock.chapter);
    if (!position) {
        warnings.push_back("stored chapter " + unlock.chapter->level + " " + unlock.chapter->topic +
                           " no longer exists; unlocked chapters were recomputed from the boxes");
        return 0;
    }
    return *position;
}

} // namespace

LevelLoad loadLevelData(const std::filesystem::path& root, const std::string& target, const std::string& native,
                        Direction direction) {
    LevelLoad load;
    LevelData& data = load.data;
    data.targetLanguage = target;
    data.nativeLanguage = native;
    data.direction = direction;

    LevelChainLoad chain = loadLevelChain(root / "data", target, native);
    data.chain = std::move(chain.chain);
    load.warnings = chain.errors;

    const ProgressLoadResult progress = loadProgressFile(progressFilePath(root, key(data)));
    const UnlockLoadResult unlock = loadUnlockFile(unlockFilePath(root, key(data)));
    const ProgressLoadResult gaps = loadProgressFile(progressFilePath(root, gapProgressKey(target)));
    if (!progress.ok) load.errors.push_back(progress.error);
    if (!unlock.ok) load.errors.push_back(unlock.error);
    if (!gaps.ok) load.errors.push_back(gaps.error);
    load.ok = load.errors.empty();
    if (!load.ok) return load;

    data.progress = progress.progress;
    data.gapProgress = gaps.progress;
    const std::size_t stored = storedCount(data.chain, unlock, load.warnings);
    data.unlocked = unlockedChapterCount(data.chain, data.progress, stored);
    if (data.unlocked > stored && !saveLevelUnlock(root, data)) {
        load.warnings.push_back("could not save the unlocked chapters");
    }
    return load;
}

bool saveLevelProgress(const std::filesystem::path& root, const LevelData& data) {
    return saveProgressFile(progressFilePath(root, key(data)), data.progress);
}

bool saveLevelUnlock(const std::filesystem::path& root, const LevelData& data) {
    if (data.unlocked == 0) return true;  // empty chain: nothing to store
    return saveUnlockFile(unlockFilePath(root, key(data)), chapterRefAt(data.chain, data.unlocked));
}

bool saveGapProgress(const std::filesystem::path& root, const LevelData& data) {
    return saveProgressFile(progressFilePath(root, gapProgressKey(data.targetLanguage)), data.gapProgress);
}
