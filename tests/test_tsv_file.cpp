// Tests for src/Storage/TsvFile.*
#include "Storage/TsvFile.h"
#include "test_support.h"

#include <fstream>

namespace {

const std::vector<std::string> kHeader = {"id", "word", "hint", "example_sentence"};

void writeRaw(const std::filesystem::path& path, const std::string& content) {
    std::ofstream file(path, std::ios::binary);
    file << content;
}

void testFieldValidation() {
    CHECK(isValidTsvField("la casa"));
    CHECK(isValidTsvField(""));
    CHECK(isValidTsvField("Satz # mit Raute | und Strich"));
    CHECK(!isValidTsvField("a\tb"));
    CHECK(!isValidTsvField("a\nb"));
    CHECK(!isValidTsvField("a\rb"));
}

void testWriteAndReadRoundTrip() {
    test_support::TempDir folder;
    const auto path = folder.path() / "sub" / "dir" / "file.tsv";  // parent folders are created
    const TsvTable table{kHeader, {{"family_0001", "la madre", "", "Mi madre # cocina."},
                                   {"family_0002", "el padre", "masculin", ""}}};
    CHECK(writeTsvFile(path, table));
    CHECK(!std::filesystem::exists(path.string() + ".tmp"));

    const TsvReadResult read = readTsvFile(path, kHeader);
    CHECK(read.status == TsvStatus::Ok);
    CHECK(read.table.rows == table.rows);
}

void testMissingFile() {
    test_support::TempDir folder;
    const TsvReadResult read = readTsvFile(folder.path() / "none.tsv", kHeader);
    CHECK(read.status == TsvStatus::Missing);
    CHECK(read.table.rows.empty());
}

void testHeaderOnlyFileHasNoRows() {
    test_support::TempDir folder;
    writeRaw(folder.path() / "f.tsv", "id\tword\thint\texample_sentence\n");
    const TsvReadResult read = readTsvFile(folder.path() / "f.tsv", kHeader);
    CHECK(read.status == TsvStatus::Ok);
    CHECK(read.table.rows.empty());
}

void testWindowsLineEndingsBomAndEmptyLines() {
    test_support::TempDir folder;
    writeRaw(folder.path() / "f.tsv", "\xEF\xBB\xBFid\tword\thint\texample_sentence\r\n\r\na\tb\tc\td\r\n\n");
    const TsvReadResult read = readTsvFile(folder.path() / "f.tsv", kHeader);
    CHECK(read.status == TsvStatus::Ok);
    CHECK_EQ(read.table.rows.size(), 1u);
    CHECK(read.table.rows.at(0) == std::vector<std::string>({"a", "b", "c", "d"}));
}

void testInvalidFilesReportFileAndLine() {
    test_support::TempDir folder;
    const auto path = folder.path() / "f.tsv";

    writeRaw(path, "");
    CHECK(readTsvFile(path, kHeader).status == TsvStatus::Invalid);

    writeRaw(path, "id\tword\n");
    const TsvReadResult wrongHeader = readTsvFile(path, kHeader);
    CHECK(wrongHeader.status == TsvStatus::Invalid);
    CHECK(wrongHeader.error.find(":1: header must be") != std::string::npos);

    writeRaw(path, "id\tword\thint\texample_sentence\na\tb\tc\td\na\tb\tc\n");
    const TsvReadResult tooFew = readTsvFile(path, kHeader);
    CHECK(tooFew.status == TsvStatus::Invalid);
    CHECK(tooFew.error.find(":3: expected 4 fields, found 3") != std::string::npos);

    writeRaw(path, "id\tword\thint\texample_sentence\na\tb\tc\td\te\n");
    CHECK(readTsvFile(path, kHeader).status == TsvStatus::Invalid);
}

void testTrailingEmptyFieldsAreKept() {
    test_support::TempDir folder;
    writeRaw(folder.path() / "f.tsv", "id\tword\thint\texample_sentence\na\tb\t\t\n");
    const TsvReadResult read = readTsvFile(folder.path() / "f.tsv", kHeader);
    CHECK(read.status == TsvStatus::Ok);
    CHECK(read.table.rows.at(0) == std::vector<std::string>({"a", "b", "", ""}));
}

void testWriteRejectsBadDataAndKeepsOldFile() {
    test_support::TempDir folder;
    const auto path = folder.path() / "f.tsv";
    CHECK(writeTsvFile(path, TsvTable{kHeader, {{"a", "b", "c", "d"}}}));

    CHECK(!writeTsvFile(path, TsvTable{kHeader, {{"a", "b\tx", "c", "d"}}}));  // tab in field
    CHECK(!writeTsvFile(path, TsvTable{kHeader, {{"a", "b"}}}));               // too few fields
    const TsvReadResult read = readTsvFile(path, kHeader);
    CHECK(read.status == TsvStatus::Ok);
    CHECK(read.table.rows.at(0).at(1) == "b");
}

} // namespace

int main() {
    testFieldValidation();
    testWriteAndReadRoundTrip();
    testMissingFile();
    testHeaderOnlyFileHasNoRows();
    testWindowsLineEndingsBomAndEmptyLines();
    testInvalidFilesReportFileAndLine();
    testTrailingEmptyFieldsAreKept();
    testWriteRejectsBadDataAndKeepsOldFile();
    return test_support::summary();
}
