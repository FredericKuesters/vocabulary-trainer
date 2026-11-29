#ifndef VOCABULARY_TRAINER_ENGINE_LEVELCHAIN_H
#define VOCABULARY_TRAINER_ENGINE_LEVELCHAIN_H

#include "Engine/StudyItem.h"

#include <string>
#include <vector>

// Level Mode: all chapters of all levels in one chain (A1 01 ... A1 24, A2 01, ...) for one
// language pair. Pure logic, no I/O.

// One chapter file as loaded: its topic and its entries in file order.
struct TopicTerms {
    std::string topic;
    std::vector<Term> terms;
};

// One chapter of the chain. targetTerms[i] and nativeTerms[i] have the same ID.
struct LevelChapter {
    std::string level;   // "A1"
    std::string topic;   // "family"
    std::vector<Term> targetTerms;
    std::vector<Term> nativeTerms;

    std::vector<std::string> ids() const;
};

using LevelChain = std::vector<LevelChapter>;

// Pairs the chapters of one level by topic and the entries by ID, in the order of the native
// master list. IDs without translation are skipped; chapters without any translated entry are
// left out.
std::vector<LevelChapter> pairChapters(const std::string& level, const std::vector<TopicTerms>& native,
                                       const std::vector<TopicTerms>& target);

// Study items of one chapter for a direction (target/native are language codes).
std::vector<StudyItem> chapterItems(const LevelChapter& chapter, Direction direction, const std::string& target,
                                    const std::string& native);

#endif // VOCABULARY_TRAINER_ENGINE_LEVELCHAIN_H
