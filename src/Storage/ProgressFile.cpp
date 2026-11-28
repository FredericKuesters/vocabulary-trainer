#include "Storage/ProgressFile.h"

#include "Engine/Leitner.h"
#include "Storage/TsvFile.h"

#include <charconv>

namespace {

ProgressLoadResult failure(const std::string& error) {
    ProgressLoadResult result;
    result.ok = false;
    result.error = error;
    return result;
}

bool parseBox(const std::string& text, int& box) {
    const char* end = text.data() + text.size();
    const auto [position, error] = std::from_chars(text.data(), end, box);
    return !text.empty() && error == std::errc() && position == end && box >= kNewBox && box <= kMaxBox;
}

} // namespace

std::filesystem::path progressFilePath(const std::filesystem::path& root, const std::string& directionKey) {
    return root / "progress" / (directionKey + ".tsv");
}

ProgressLoadResult loadProgressFile(const std::filesystem::path& path) {
    const TsvReadResult read = readTsvFile(path, kProgressHeader);
    if (read.status == TsvStatus::Missing) {
        return ProgressLoadResult{};
    }
    if (read.status == TsvStatus::Invalid) {
        return failure(read.error);
    }
    ProgressLoadResult result;
    for (std::size_t i = 0; i < read.table.rows.size(); ++i) {
        const auto& row = read.table.rows[i];
        const std::string where = path.string() + ": entry " + std::to_string(i + 1) + ": ";
        int box = 0;
        if (row[0].empty()) return failure(where + "empty id");
        if (!parseBox(row[1], box)) return failure(where + "box must be 0-6, found '" + row[1] + "'");
        if (!result.progress.emplace(row[0], box).second) return failure(where + "duplicate id " + row[0]);
    }
    return result;
}

bool saveProgressFile(const std::filesystem::path& path, const ProgressMap& progress) {
    TsvTable table{kProgressHeader, {}};
    for (const auto& [id, box] : progress) {
        table.rows.push_back({id, std::to_string(box)});
    }
    return writeTsvFile(path, table);
}
