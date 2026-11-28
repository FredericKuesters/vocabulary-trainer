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
    if (word.foreignWord.empty()) return "foreign word is empty";
    if (word.germanWord.empty()) return "German word is empty";
    return "";
}

} // namespace

std::vector<std::string> myWordsHeader(const std::string& language) {
    return {"id", language + "_word", "de_word", "hint", language + "_example", "de_example"};
}

std::filesystem::path myWordsFilePath(const std::filesystem::path& root, const std::string& language) {
    return root / "user" / ("my_words_" + language + ".tsv");
}

MyWordsLoadResult loadMyWordsFile(const std::filesystem::path& path, const std::string& language) {
    const TsvReadResult read = readTsvFile(path, myWordsHeader(language));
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

bool saveMyWordsFile(const std::filesystem::path& path, const std::string& language, const std::vector<MyWord>& words) {
    TsvTable table{myWordsHeader(language), {}};
    for (const MyWord& w : words) {
        table.rows.push_back({w.id, w.foreignWord, w.germanWord, w.hint, w.foreignExample, w.germanExample});
    }
    return writeTsvFile(path, table);
}
