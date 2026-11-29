#include "Storage/TsvFile.h"

#include <fstream>
#include <system_error>

namespace {

const std::string kByteOrderMark = "\xEF\xBB\xBF";

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        const std::size_t tab = line.find('\t', start);
        if (tab == std::string::npos) {
            fields.push_back(line.substr(start));
            return fields;
        }
        fields.push_back(line.substr(start, tab - start));
        start = tab + 1;
    }
}

void stripLineEnding(std::string& line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
}

TsvReadResult invalid(const std::filesystem::path& path, std::size_t lineNumber, const std::string& reason) {
    TsvReadResult result;
    result.status = TsvStatus::Invalid;
    result.error = path.string() + ":" + std::to_string(lineNumber) + ": " + reason;
    return result;
}

std::string joinFields(const std::vector<std::string>& fields) {
    std::string line;
    for (std::size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) line += '\t';
        line += fields[i];
    }
    return line;
}

bool rowIsWritable(const std::vector<std::string>& row, std::size_t columns) {
    if (row.size() != columns) return false;
    for (const std::string& field : row) {
        if (!isValidTsvField(field)) return false;
    }
    return true;
}

} // namespace

bool isValidTsvField(const std::string& field) {
    return field.find_first_of("\t\n\r") == std::string::npos;
}

TsvReadResult readTsvFile(const std::filesystem::path& path, const std::vector<std::string>& expectedHeader) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return TsvReadResult{};  // Missing
    }

    std::string line;
    if (!std::getline(file, line)) {
        return invalid(path, 1, "missing header line");
    }
    if (line.rfind(kByteOrderMark, 0) == 0) {
        line.erase(0, kByteOrderMark.size());
    }
    stripLineEnding(line);
    if (splitTabs(line) != expectedHeader) {
        return invalid(path, 1, "header must be: " + joinFields(expectedHeader));
    }

    TsvReadResult result;
    result.status = TsvStatus::Ok;
    result.table.header = expectedHeader;
    std::size_t lineNumber = 1;
    while (std::getline(file, line)) {
        ++lineNumber;
        stripLineEnding(line);
        if (line.empty()) continue;
        std::vector<std::string> fields = splitTabs(line);
        if (fields.size() != expectedHeader.size()) {
            return invalid(path, lineNumber, "expected " + std::to_string(expectedHeader.size()) +
                                                 " fields, found " + std::to_string(fields.size()));
        }
        result.table.rows.push_back(std::move(fields));
    }
    return result;
}

bool writeTsvFile(const std::filesystem::path& path, const TsvTable& table) {
    if (!rowIsWritable(table.header, table.header.size())) return false;
    for (const auto& row : table.rows) {
        if (!rowIsWritable(row, table.header.size())) return false;
    }

    std::error_code error;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) return false;
    }
    std::filesystem::path temporary = path;
    temporary += ".tmp";
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        if (!file.is_open()) return false;
        file << joinFields(table.header) << '\n';
        for (const auto& row : table.rows) {
            file << joinFields(row) << '\n';
        }
        if (!file.flush()) return false;
    }
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::filesystem::remove(temporary, error);
        return false;
    }
    return true;
}
