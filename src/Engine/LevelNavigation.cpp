#include "Engine/LevelNavigation.h"

#include <algorithm>

namespace {

// Highest unlocked chapter, kept inside the chain (at least 1 for a non-empty chain).
std::size_t highestUnlocked(const LevelChain& chain, std::size_t unlocked) {
    if (chain.empty()) return 0;
    return std::clamp<std::size_t>(unlocked, 1, chain.size());
}

} // namespace

std::size_t jumpChapter(const LevelChain& chain, std::size_t unlocked, const std::optional<ChapterRef>& remembered) {
    const std::size_t highest = highestUnlocked(chain, unlocked);
    if (remembered) {
        const std::optional<std::size_t> position = chapterPosition(chain, *remembered);
        if (position && *position <= highest) return *position;
    }
    return highest;
}

std::string jumpLevel(const LevelChain& chain, std::size_t unlocked, const std::string& remembered) {
    const std::size_t highest = highestUnlocked(chain, unlocked);
    if (highest == 0) return "";
    for (std::size_t i = 0; i < highest; ++i) {
        if (chain[i].level == remembered) return remembered;  // its first chapter is unlocked
    }
    return chain[highest - 1].level;
}
