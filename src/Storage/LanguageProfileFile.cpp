#include "Storage/LanguageProfileFile.h"

#include "Engine/Utf8Text.h"
#include "Storage/TsvFile.h"

#include <algorithm>
#include <optional>
#include <system_error>

namespace fs = std::filesystem;

namespace {

// Parses "x=y". `x` must be exactly one character; `y` one character if `singleTarget`, else 1+.
std::optional<std::pair<std::string, std::string>> parsePair(const std::string& value, bool singleTarget) {
    const std::size_t equals = value.find('=');
    if (equals == std::string::npos) return std::nullopt;
    const std::string from = value.substr(0, equals);
    const std::string to = value.substr(equals + 1);
    const std::size_t toLength = decodeUtf8(to).size();
    if (decodeUtf8(from).size() != 1 || toLength == 0 || (singleTarget && toLength != 1)) return std::nullopt;
    return std::make_pair(from, to);
}

// Applies one key/value line. Returns an error text, or "" if the line is fine.
std::string applyLine(LanguageProfile& profile, const std::string& key, const std::string& value,
                      int& nameCount, int& articleRuleCount) {
    if (key == "name") {
        ++nameCount;
        profile.name = value;
        return value.empty() ? "name is empty" : "";
    }
    if (key == "article") {
        profile.articles.push_back(value);
        return value.empty() || value.find(' ') != std::string::npos ? "article must be one word" : "";
    }
    if (key == "answer_article") {
        ++articleRuleCount;
        if (value == "required") profile.answerArticle = ArticleRule::Required;
        else if (value == "optional") profile.answerArticle = ArticleRule::Optional;
        else return "answer_article must be 'required' or 'optional'";
        return "";
    }
    if (key == "spelling" || key == "accent") {
        const auto pair = parsePair(value, key == "accent");
        if (!pair) return key + " must look like " + (key == "accent" ? "'á=a'" : "'ä=ae'") + ", found '" + value + "'";
        (key == "accent" ? profile.accents : profile.spellings).push_back(*pair);
        return "";
    }
    return "unknown key '" + key + "'";
}

ProfileLoadResult failure(const fs::path& path, const std::string& reason) {
    ProfileLoadResult result;
    result.error = path.string() + ": " + reason;
    return result;
}

} // namespace

fs::path languageProfilePath(const fs::path& dataRoot, const std::string& code) {
    return dataRoot / code / "language.tsv";
}

ProfileLoadResult loadLanguageProfile(const fs::path& dataRoot, const std::string& code) {
    const fs::path path = languageProfilePath(dataRoot, code);
    const TsvReadResult read = readTsvFile(path, kLanguageProfileHeader);
    if (read.status == TsvStatus::Missing) return failure(path, "file is missing");
    if (read.status == TsvStatus::Invalid) {
        ProfileLoadResult result;
        result.error = read.error;
        return result;
    }

    ProfileLoadResult result;
    result.profile.code = code;
    int nameCount = 0;
    int articleRuleCount = 0;
    for (std::size_t i = 0; i < read.table.rows.size(); ++i) {
        const auto& row = read.table.rows[i];
        const std::string error = applyLine(result.profile, row[0], row[1], nameCount, articleRuleCount);
        if (!error.empty()) return failure(path, "entry " + std::to_string(i + 1) + ": " + error);
    }
    if (nameCount != 1) return failure(path, "'name' must appear exactly once");
    if (articleRuleCount != 1) return failure(path, "'answer_article' must appear exactly once");
    result.ok = true;
    return result;
}

TargetLanguagesLoad loadTargetLanguages(const fs::path& dataRoot, const std::string& nativeCode) {
    std::vector<std::string> codes;
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(dataRoot, error)) {
        const std::string code = entry.path().filename().string();
        if (entry.is_directory() && code != nativeCode && fs::exists(languageProfilePath(dataRoot, code))) {
            codes.push_back(code);
        }
    }
    std::sort(codes.begin(), codes.end());

    TargetLanguagesLoad load;
    for (const std::string& code : codes) {
        ProfileLoadResult profile = loadLanguageProfile(dataRoot, code);
        if (profile.ok) load.profiles.push_back(std::move(profile.profile));
        else load.errors.push_back(profile.error);
    }
    return load;
}
