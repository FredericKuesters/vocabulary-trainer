#ifndef VOCABULARY_TRAINER_ENGINE_PROGRESS_H
#define VOCABULARY_TRAINER_ENGINE_PROGRESS_H

#include <map>
#include <string>
#include <vector>

// Learning progress of one direction: term ID -> Leitner box (0-6).
// IDs without an entry are new words (box 0). Sorted, so saved files stay stable.
using ProgressMap = std::map<std::string, int>;

// Box of `id`, or kNewBox if the word has no progress yet.
int boxOf(const ProgressMap& progress, const std::string& id);

// Applies the Leitner rule to `id` and stores the new box.
void recordAnswer(ProgressMap& progress, const std::string& id, bool correct);

// Removes all progress of `id` (e.g. after deleting a word).
void forgetProgress(ProgressMap& progress, const std::string& id);

// Sum of the boxes of `ids` divided by (number of ids * 6), as percent 0-100.
// No ids -> 0.
double progressPercent(const std::vector<std::string>& ids, const ProgressMap& progress);

#endif // VOCABULARY_TRAINER_ENGINE_PROGRESS_H
