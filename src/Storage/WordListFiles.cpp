#include "Storage/WordListFiles.h"

#include "Storage/GapSentenceFiles.h"
#include "Storage/TsvFile.h"

#include <algorithm>
#include <cctype>
#include <system_error>

namespace fs = std::filesystem;

namespace {

// Sorted names of all *.tsv files in `folder`.
std::vector<std::string> chapterFileNames(const fs::path& folder) {
    std::vector<std::string> names;
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(folder, error)) {
        if (entry.is_regular_file() && entry.path().extension() == ".tsv") {
            names.push_back(entry.path().filename().string());
        }
    }
    std::sort(names.begin(), names.end());
    return names;
}

bool isZeroBytes(const fs::path& path) {
    std::error_code error;
    return fs::file_size(path, error) == 0 && !error;
}

// Attaches the extra gap sentences of gaps/<file name> to the terms of the chapter.
void attachGapSentences(Chapter& chapter, const fs::path& levelFolder, std::vector<std::string>& errors) {
    const fs::path file = levelFolder / kGapFolderName / chapter.fileName;
    GapSentencesLoad load = loadGapSentences(file);
    if (!load.error.empty()) {
        errors.push_back(load.error);
        return;
    }
    for (auto& [id, sentences] : load.byId) {
        const auto term = std::find_if(chapter.terms.begin(), chapter.terms.end(),
                                       [&id](const Term& t) { return t.id == id; });
        if (term == chapter.terms.end()) {
            errors.push_back(file.string() + ": id " + id + " is not in the chapter");
            continue;
        }
        term->extraGapSentences = std::move(sentences);
    }
}

Term termFromRow(const std::vector<std::string>& row) {
    return Term{row[0], row[1], row[3], row[4], row[2]};
}

} // namespace

std::string topicFromFileName(const std::string& fileName) {
    const std::string stem = fs::path(fileName).stem().string();
    const bool hasNumberPrefix = stem.size() > 3 && std::isdigit(static_cast<unsigned char>(stem[0])) &&
                                 std::isdigit(static_cast<unsigned char>(stem[1])) && stem[2] == '_';
    return hasNumberPrefix ? stem.substr(3) : stem;
}

std::vector<std::string> availableLevels(const fs::path& dataRoot, const std::string& language) {
    std::vector<std::string> levels;
    for (const std::string& level : kCefrLevels) {
        std::error_code error;
        if (fs::is_directory(dataRoot / language / level, error)) {
            levels.push_back(level);
        }
    }
    return levels;
}

LevelLoadResult loadLevel(const fs::path& dataRoot, const std::string& language, const std::string& level) {
    LevelLoadResult result;
    const fs::path folder = dataRoot / language / level;
    for (const std::string& fileName : chapterFileNames(folder)) {
        const fs::path path = folder / fileName;
        if (isZeroBytes(path)) continue;

        const TsvReadResult read = readTsvFile(path, kWordListHeader);
        if (read.status != TsvStatus::Ok) {
            result.errors.push_back(read.error);
            continue;
        }
        if (read.table.rows.empty()) continue;

        Chapter chapter{level, fileName, topicFromFileName(fileName), {}};
        for (const auto& row : read.table.rows) {
            chapter.terms.push_back(termFromRow(row));
        }
        attachGapSentences(chapter, folder, result.errors);
        result.chapters.push_back(std::move(chapter));
    }
    return result;
}
