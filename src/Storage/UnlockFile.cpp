#include "Storage/UnlockFile.h"

#include "Storage/TsvFile.h"
#include "Storage/WordListFiles.h"

#include <algorithm>
#include <cctype>

namespace {

UnlockLoadResult failure(const std::filesystem::path& path, const std::string& reason) {
    UnlockLoadResult result;
    result.ok = false;
    result.error = path.string() + ": " + reason;
    return result;
}

bool isCefrLevel(const std::string& level) {
    return std::find(kCefrLevels.begin(), kCefrLevels.end(), level) != kCefrLevels.end();
}

bool isTopic(const std::string& topic) {
    return !topic.empty() && std::all_of(topic.begin(), topic.end(), [](unsigned char c) {
        return std::islower(c) || std::isdigit(c) || c == '_';
    });
}

} // namespace

std::filesystem::path unlockFilePath(const std::filesystem::path& root, const std::string& directionKey) {
    return root / "progress" / (directionKey + "_unlock.tsv");
}

UnlockLoadResult loadUnlockFile(const std::filesystem::path& path) {
    const TsvReadResult read = readTsvFile(path, kUnlockHeader);
    if (read.status == TsvStatus::Missing) return UnlockLoadResult{};
    if (read.status == TsvStatus::Invalid) {
        UnlockLoadResult result;
        result.ok = false;
        result.error = read.error;
        return result;
    }
    std::optional<std::string> level;
    std::optional<std::string> topic;
    for (const auto& row : read.table.rows) {
        std::optional<std::string>* slot = row[0] == "level" ? &level : row[0] == "topic" ? &topic : nullptr;
        if (slot == nullptr) return failure(path, "unknown key '" + row[0] + "'");
        if (slot->has_value()) return failure(path, "key '" + row[0] + "' appears twice");
        *slot = row[1];
    }
    if (!level || !topic) return failure(path, "keys 'level' and 'topic' are required");
    if (!isCefrLevel(*level)) return failure(path, "level must be A1 ... C2, found '" + *level + "'");
    if (!isTopic(*topic)) return failure(path, "topic must be lower case, found '" + *topic + "'");
    UnlockLoadResult result;
    result.chapter = ChapterRef{*level, *topic};
    return result;
}

bool saveUnlockFile(const std::filesystem::path& path, const ChapterRef& chapter) {
    return writeTsvFile(path, TsvTable{kUnlockHeader, {{"level", chapter.level}, {"topic", chapter.topic}}});
}
