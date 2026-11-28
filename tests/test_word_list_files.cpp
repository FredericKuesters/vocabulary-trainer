// Tests for src/Storage/WordListFiles.* (fixtures in tests/fixtures/data)
#include "Storage/WordListFiles.h"
#include "test_support.h"

#include <fstream>

namespace {

const std::filesystem::path kData = std::filesystem::path(VT_FIXTURE_DIR) / "data";

void testTopicFromFileName() {
    CHECK_EQ(topicFromFileName("01_family.tsv"), std::string("family"));
    CHECK_EQ(topicFromFileName("12_daily_routine.tsv"), std::string("daily_routine"));
    CHECK_EQ(topicFromFileName("family.tsv"), std::string("family"));
    CHECK_EQ(topicFromFileName("1_family.tsv"), std::string("1_family"));
}

void testAvailableLevelsInCefrOrder() {
    CHECK(availableLevels(kData, "es") == std::vector<std::string>({"A1", "A2"}));
    CHECK(availableLevels(kData, "de") == std::vector<std::string>({"A1"}));
    CHECK(availableLevels(kData, "fr").empty());
}

void testLoadLevelSkipsEmptyFilesAndKeepsOrder() {
    const LevelLoadResult result = loadLevel(kData, "es", "A1");
    CHECK(result.errors.empty());
    CHECK_EQ(result.chapters.size(), 2u);  // header-only and 0-byte files are no chapters
    CHECK_EQ(result.chapters.at(0).fileName, std::string("01_family.tsv"));
    CHECK_EQ(result.chapters.at(0).topic, std::string("family"));
    CHECK_EQ(result.chapters.at(0).level, std::string("A1"));
    CHECK_EQ(result.chapters.at(1).fileName, std::string("03_food.tsv"));  // gap in numbering is fine
}

void testLoadLevelReadsTerms() {
    const LevelLoadResult result = loadLevel(kData, "de", "A1");
    const Term& mother = result.chapters.at(0).terms.at(0);
    CHECK_EQ(mother.id, std::string("family_0001"));
    CHECK_EQ(mother.word, std::string("die Mutter | die Mama"));
    CHECK_EQ(mother.hint, std::string("weibliches Elternteil"));
    CHECK_EQ(mother.exampleSentence, std::string("Meine Mutter kocht gern."));
    CHECK_EQ(result.chapters.at(1).terms.size(), 2u);
}

void testMissingLevelIsEmpty() {
    const LevelLoadResult result = loadLevel(kData, "es", "C2");
    CHECK(result.chapters.empty());
    CHECK(result.errors.empty());
}

void testInvalidFileIsReportedAndSkipped() {
    test_support::TempDir folder;
    const auto level = folder.path() / "es" / "A1";
    std::filesystem::create_directories(level);
    std::ofstream(level / "01_ok.tsv") << "id\tword\thint\texample_sentence\na\tb\tc\td\n";
    std::ofstream(level / "02_broken.tsv") << "id\tword\n";

    const LevelLoadResult result = loadLevel(folder.path(), "es", "A1");
    CHECK_EQ(result.chapters.size(), 1u);
    CHECK_EQ(result.errors.size(), 1u);
    CHECK(result.errors.at(0).find("02_broken.tsv:1:") != std::string::npos);
}

} // namespace

int main() {
    testTopicFromFileName();
    testAvailableLevelsInCefrOrder();
    testLoadLevelSkipsEmptyFilesAndKeepsOrder();
    testLoadLevelReadsTerms();
    testMissingLevelIsEmpty();
    testInvalidFileIsReportedAndSkipped();
    return test_support::summary();
}
