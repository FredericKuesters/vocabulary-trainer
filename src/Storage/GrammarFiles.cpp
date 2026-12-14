#include "Storage/GrammarFiles.h"

#include "Engine/AnswerCheck.h"
#include "Storage/TsvFile.h"

#include <algorithm>
#include <map>
#include <system_error>

namespace fs = std::filesystem;

namespace {

const std::vector<std::string> kRequiredKeys = {"title", "rule", "mistake", "correction"};
const std::string kFormsHeaderKey = "forms_header";
const std::string kKeyWordsKey = "key_words";

std::vector<fs::path> packFolders(const fs::path& grammarFolder) {
    std::vector<fs::path> folders;
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(grammarFolder, error)) {
        if (entry.is_directory()) folders.push_back(entry.path());
    }
    std::sort(folders.begin(), folders.end());
    return folders;
}

// Reads pack.tsv into `pack`. Returns an error text, or "" if it is valid.
std::string readPackInfo(const fs::path& file, GrammarPack& pack) {
    const TsvReadResult read = readTsvFile(file, kGrammarPackHeader);
    if (read.status == TsvStatus::Missing) return file.string() + ": file is missing";
    if (read.status == TsvStatus::Invalid) return read.error;
    std::map<std::string, std::string> values;
    for (const auto& row : read.table.rows) {
        const bool known = row[0] == kFormsHeaderKey || row[0] == kKeyWordsKey ||
                           std::find(kRequiredKeys.begin(), kRequiredKeys.end(), row[0]) != kRequiredKeys.end();
        if (!known) return file.string() + ": unknown key '" + row[0] + "'";
        if (!values.emplace(row[0], row[1]).second) return file.string() + ": key '" + row[0] + "' appears twice";
    }
    for (const std::string& key : kRequiredKeys) {
        if (values[key].empty()) return file.string() + ": key '" + key + "' is missing or empty";
    }
    pack.title = values["title"];
    pack.formsHeader = splitAlternatives(values[kFormsHeaderKey]);
    pack.keyWords = splitAlternatives(values[kKeyWordsKey]);
    pack.rule = values["rule"];
    pack.mistake = values["mistake"];
    pack.correction = values["correction"];
    return "";
}

// Reads exercises.tsv into `pack`. Returns an error text, or "" if it is valid.
std::string readExercises(const fs::path& file, GrammarPack& pack) {
    const TsvReadResult read = readTsvFile(file, kGrammarExerciseHeader);
    if (read.status == TsvStatus::Missing) return file.string() + ": file is missing";
    if (read.status == TsvStatus::Invalid) return read.error;
    for (const auto& row : read.table.rows) {
        const std::optional<GrammarStage> stage = parseGrammarStage(row[1]);
        if (!stage) return file.string() + ": unknown stage '" + row[1] + "' (id " + row[0] + ")";
        pack.exercises.push_back({row[0], *stage, row[2], row[3], splitAlternatives(row[4]), row[5], row[6], row[7],
                                  splitAlternatives(row[8])});
    }
    if (pack.exercises.empty()) return file.string() + ": no exercises";
    return "";
}

// Reads the optional forms.tsv. Returns an error text, or "" if it is valid or missing.
std::string readForms(const fs::path& file, GrammarPack& pack) {
    const TsvReadResult read = readTsvFile(file, kGrammarFormsHeader);
    if (read.status == TsvStatus::Missing) {
        return pack.formsHeader.empty() ? "" : file.string() + ": file is missing (pack.tsv has forms_header)";
    }
    if (read.status == TsvStatus::Invalid) return read.error;
    if (pack.formsHeader.empty()) return file.string() + ": pack.tsv needs forms_header";
    for (const auto& row : read.table.rows) {
        GrammarFormRow form{row[0], splitAlternatives(row[1])};
        if (form.forms.size() != pack.formsHeader.size()) {
            return file.string() + ": row '" + row[0] + "' needs " + std::to_string(pack.formsHeader.size()) + " forms";
        }
        pack.forms.push_back(std::move(form));
    }
    if (pack.forms.empty()) return file.string() + ": no rows";
    return "";
}

} // namespace

GrammarLoad loadGrammarPacks(const fs::path& dataRoot, const std::string& language, const std::string& level) {
    GrammarLoad load;
    for (const fs::path& folder : packFolders(dataRoot / language / level / kGrammarFolderName)) {
        GrammarPack pack;
        pack.level = level;
        pack.folder = folder.filename().string();
        std::string error = readPackInfo(folder / "pack.tsv", pack);
        if (error.empty()) error = readForms(folder / "forms.tsv", pack);
        if (error.empty()) error = readExercises(folder / "exercises.tsv", pack);
        if (!error.empty()) {
            load.errors.push_back(error);
            continue;
        }
        load.packs.push_back(std::move(pack));
    }
    return load;
}
