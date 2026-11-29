#include "Engine/LevelProgress.h"

#include "Engine/Leitner.h"

#include <algorithm>

namespace {

std::vector<std::string> idsWhere(const LevelChain& chain, const std::string* level) {
    std::vector<std::string> ids;
    for (const LevelChapter& chapter : chain) {
        if (level != nullptr && chapter.level != *level) continue;
        const std::vector<std::string> chapterIds = chapter.ids();
        ids.insert(ids.end(), chapterIds.begin(), chapterIds.end());
    }
    return ids;
}

// Highest chapter reached from the first `unlocked` chapters (k + lowest box in k).
std::size_t reach(const LevelChain& chain, const ProgressMap& progress, std::size_t unlocked) {
    std::size_t highest = unlocked;
    for (std::size_t k = 1; k <= unlocked; ++k) {
        highest = std::max(highest, k + static_cast<std::size_t>(lowestBox(chain[k - 1], progress)));
    }
    return std::min(highest, chain.size());
}

} // namespace

int lowestBox(const LevelChapter& chapter, const ProgressMap& progress) {
    int lowest = kMaxBox;
    for (const std::string& id : chapter.ids()) {
        lowest = std::min(lowest, boxOf(progress, id));
    }
    return chapter.nativeTerms.empty() ? kNewBox : lowest;
}

std::size_t unlockedChapterCount(const LevelChain& chain, const ProgressMap& progress, std::size_t storedCount) {
    if (chain.empty()) return 0;
    std::size_t unlocked = std::clamp<std::size_t>(storedCount, 1, chain.size());
    while (true) {  // terminates: `unlocked` only grows and is limited by chain.size()
        const std::size_t next = reach(chain, progress, unlocked);
        if (next == unlocked) return std::max(unlocked, std::min(storedCount, chain.size()));
        unlocked = next;
    }
}

std::optional<std::size_t> chapterPosition(const LevelChain& chain, const ChapterRef& ref) {
    for (std::size_t i = 0; i < chain.size(); ++i) {
        if (chain[i].level == ref.level && chain[i].topic == ref.topic) return i + 1;
    }
    return std::nullopt;
}

ChapterRef chapterRefAt(const LevelChain& chain, std::size_t position) {
    const LevelChapter& chapter = chain.at(position - 1);
    return {chapter.level, chapter.topic};
}

double chapterPercent(const LevelChapter& chapter, const ProgressMap& progress) {
    return progressPercent(chapter.ids(), progress);
}

double levelPercent(const LevelChain& chain, const std::string& level, const ProgressMap& progress) {
    return progressPercent(idsWhere(chain, &level), progress);
}

double languagePercent(const LevelChain& chain, const ProgressMap& progress) {
    return progressPercent(idsWhere(chain, nullptr), progress);
}
