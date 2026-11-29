#include "Storage/MyWordsFile.h"

#include "Storage/TsvFile.h"

#include <set>

namespace {

MyWordsLoadResult failure(const std::string& error) {
    MyWordsLoadResult result;
    result.ok = false;
    result.error = error;
    return result;
}

MyWord wordFromRow(const std::vector<std::string>& row) {
    return MyWord{row[0], row[1], row[2], row[3], row[4], row[5]};
}

// Empty string if the word is valid, otherwise the reason.
std::string problemOf(const MyWord& word, const std::set<std::string>& seenIds) {
    if (!customIdNumber(word.id)) return "id must look like custom_0001, found '" + word.id + "'";
    if (seenIds.count(word.id) > 0) return "duplicate id " + word.id;
    if (word.targetWord.empty()) return "target language word is empty";
    if (word.nativeWord.empty()) return "native language word is empty";
    return "";
}

} // namespace

std::vector<std::string> myWordsHeader(const std::string& target, const std::string& native) {
    return {"id", target + "_word", native + "_word", "hint", target + "_example", native + "_example"};
}

std::filesystem::path myWordsFilePath(const std::filesystem::path& root, const std::string& target,
                                      const std::string& native) {
    return root / "user" / ("my_words_" + target + "_" + native + ".tsv");
}

MyWordsLoadResult loadMyWordsFile(const std::filesystem::path& path, const std::string& target,
                                  const std::string& native) {
    const TsvReadResult read = readTsvFile(path, myWordsHeader(target, native));
    if (read.status == TsvStatus::Missing) {
        return MyWordsLoadResult{};
    }
    if (read.status == TsvStatus::Invalid) {
        return failure(read.error);
    }
    MyWordsLoadResult result;
    std::set<std::string> seenIds;
    for (std::size_t i = 0; i < read.table.rows.size(); ++i) {
        const MyWord word = wordFromRow(read.table.rows[i]);
        const std::string problem = problemOf(word, seenIds);
        if (!problem.empty()) {
            return failure(path.string() + ": entry " + std::to_string(i + 1) + ": " + problem);
        }
        seenIds.insert(word.id);
        result.words.push_back(word);
    }
    return result;
}

bool saveMyWordsFile(const std::filesystem::path& path, const std::string& target, const std::string& native,
                     const std::vector<MyWord>& words) {
    TsvTable table{myWordsHeader(target, native), {}};
    for (const MyWord& w : words) {
        table.rows.push_back({w.id, w.targetWord, w.nativeWord, w.hint, w.targetExample, w.nativeExample});
    }
    return writeTsvFile(path, table);
}
