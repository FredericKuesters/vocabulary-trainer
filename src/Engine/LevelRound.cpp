#include "Engine/LevelRound.h"

#include "Engine/Leitner.h"

#include <algorithm>

namespace {

std::vector<std::size_t> shuffled(std::vector<std::size_t> positions, std::mt19937& random) {
    std::shuffle(positions.begin(), positions.end(), random);
    return positions;
}

int boxAt(const LevelChapter& chapter, const ProgressMap& progress, std::size_t position) {
    return boxOf(progress, chapter.nativeTerms[position].id);
}

} // namespace

std::vector<std::size_t> boxPositions(const LevelChapter& chapter, const ProgressMap& progress, int box,
                                      std::mt19937& random) {
    std::vector<std::size_t> positions;
    for (std::size_t i = 0; i < chapter.nativeTerms.size(); ++i) {
        if (boxAt(chapter, progress, i) == box) positions.push_back(i);
    }
    return shuffled(positions, random);
}

std::vector<std::size_t> roundPositions(const LevelChapter& chapter, const ProgressMap& progress, std::size_t size,
                                        std::mt19937& random) {
    std::vector<std::size_t> round;
    for (int box = kNewBox; box <= kMaxBox && round.size() < size; ++box) {
        for (std::size_t position : boxPositions(chapter, progress, box, random)) {
            if (round.size() == size) break;
            round.push_back(position);
        }
    }
    return round;
}

std::vector<std::size_t> boxCounts(const LevelChapter& chapter, const ProgressMap& progress) {
    std::vector<std::size_t> counts(kMaxBox + 1, 0);
    for (std::size_t i = 0; i < chapter.nativeTerms.size(); ++i) {
        ++counts[static_cast<std::size_t>(boxAt(chapter, progress, i))];
    }
    return counts;
}

UnlockNews unlockNews(const LevelChain& chain, std::size_t before, std::size_t after) {
    UnlockNews news;
    for (std::size_t position = before + 1; position <= std::min(after, chain.size()); ++position) {
        news.chapters.push_back(position);
        const bool firstOfLevel = position == 1 || chain[position - 2].level != chain[position - 1].level;
        if (firstOfLevel) news.levels.push_back(chain[position - 1].level);
    }
    return news;
}

std::vector<std::string> chainLevels(const LevelChain& chain) {
    std::vector<std::string> levels;
    for (const LevelChapter& chapter : chain) {
        if (levels.empty() || levels.back() != chapter.level) levels.push_back(chapter.level);
    }
    return levels;
}

std::vector<std::size_t> levelPositions(const LevelChain& chain, const std::string& level) {
    std::vector<std::size_t> positions;
    for (std::size_t i = 0; i < chain.size(); ++i) {
        if (chain[i].level == level) positions.push_back(i + 1);
    }
    return positions;
}
