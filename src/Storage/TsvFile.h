#ifndef VOCABULARY_TRAINER_STORAGE_TSVFILE_H
#define VOCABULARY_TRAINER_STORAGE_TSVFILE_H

#include <filesystem>
#include <string>
#include <vector>

// Tab-separated files with a header line. Used for data/, progress/ and user/.

struct TsvTable {
    std::vector<std::string> header;
    std::vector<std::vector<std::string>> rows;
};

enum class TsvStatus {
    Ok,
    Missing,  // file does not exist
    Invalid,  // file exists but does not match the expected format (see error)
};

struct TsvReadResult {
    TsvStatus status = TsvStatus::Missing;
    TsvTable table;
    std::string error;  // "<file>:<line>: <reason>" when Invalid
};

// A field may not contain tabs or line breaks.
bool isValidTsvField(const std::string& field);

// Reads a TSV file. The first line must equal `expectedHeader`; every other non-empty line must
// have exactly as many fields. Windows line endings and a UTF-8 byte order mark are accepted.
TsvReadResult readTsvFile(const std::filesystem::path& path, const std::vector<std::string>& expectedHeader);

// Writes header and rows (creating parent folders). Writes to a temporary file first and renames
// it, so an interrupted write never leaves a half file. Returns false for invalid fields,
// rows with the wrong number of fields or I/O errors; the existing file is then unchanged.
bool writeTsvFile(const std::filesystem::path& path, const TsvTable& table);

#endif // VOCABULARY_TRAINER_STORAGE_TSVFILE_H
