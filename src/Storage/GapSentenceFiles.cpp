#include "Storage/GapSentenceFiles.h"

#include "Storage/TsvFile.h"

GapSentencesLoad loadGapSentences(const std::filesystem::path& file) {
    GapSentencesLoad result;
    const TsvReadResult read = readTsvFile(file, kGapSentenceHeader);
    if (read.status == TsvStatus::Missing) return result;
    if (read.status == TsvStatus::Invalid) {
        result.error = read.error;
        return result;
    }
    for (const auto& row : read.table.rows) {
        result.byId[row[0]].push_back(row[1]);
    }
    return result;
}
