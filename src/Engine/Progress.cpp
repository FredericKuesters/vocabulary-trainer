#include "Engine/Progress.h"

#include "Engine/Leitner.h"

#include <algorithm>

int boxOf(const ProgressMap& progress, const std::string& id) {
    const auto entry = progress.find(id);
    return entry == progress.end() ? kNewBox : std::clamp(entry->second, kNewBox, kMaxBox);
}

void recordAnswer(ProgressMap& progress, const std::string& id, bool correct) {
    progress[id] = nextBox(boxOf(progress, id), correct);
}

void forgetProgress(ProgressMap& progress, const std::string& id) {
    progress.erase(id);
}

double progressPercent(const std::vector<std::string>& ids, const ProgressMap& progress) {
    if (ids.empty()) {
        return 0.0;
    }
    long long sum = 0;
    for (const std::string& id : ids) {
        sum += boxOf(progress, id);
    }
    return 100.0 * static_cast<double>(sum) / (static_cast<double>(ids.size()) * kMaxBox);
}
