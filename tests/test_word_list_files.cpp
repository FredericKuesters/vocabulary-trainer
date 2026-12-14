// Tests for src/Storage/WordListFiles.* (fixtures in tests/fixtures/data)
#include "Storage/LanguageProfileFile.h"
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
    std::ofstream(level / "01_ok.tsv") << "id\tword\tcontext\thint\texample_sentence\na\tb\t\tc\td\n";
    std::ofstream(level / "02_broken.tsv") << "id\tword\n";

    const LevelLoadResult result = loadLevel(folder.path(), "es", "A1");
    CHECK_EQ(result.chapters.size(), 1u);
    CHECK_EQ(result.errors.size(), 1u);
    CHECK(result.errors.at(0).find("02_broken.tsv:1:") != std::string::npos);
}

void testContextColumnIsRead() {
    test_support::TempDir folder;
    const auto level = folder.path() / "de" / "A1";
    std::filesystem::create_directories(level);
    std::ofstream(level / "01_verbs.tsv") << "id\tword\tcontext\thint\texample_sentence\n"
                                          << "verbs_0001\tsein\tdauerhaft\tEigenschaft\tIch bin Lehrer.\n"
                                          << "verbs_0002\thaben\t\tbesitzen\tIch habe Zeit.\n";
    const LevelLoadResult result = loadLevel(folder.path(), "de", "A1");
    CHECK(result.errors.empty());
    CHECK_EQ(result.chapters.at(0).terms.at(0).context, std::string("dauerhaft"));
    CHECK_EQ(result.chapters.at(0).terms.at(0).hint, std::string("Eigenschaft"));
    CHECK(result.chapters.at(0).terms.at(1).context.empty());

    std::ofstream(level / "02_old.tsv") << "id\tword\thint\texample_sentence\nold_0001\ta\tb\tc\n";
    CHECK_EQ(loadLevel(folder.path(), "de", "A1").errors.size(), 1u);  // old 4-column format is rejected
}

void testExtraGapSentencesAreAttached() {
    test_support::TempDir folder;
    const auto level = folder.path() / "es" / "A1";
    std::filesystem::create_directories(level / "gaps");
    std::ofstream(level / "01_verbs.tsv") << "id\tword\tcontext\thint\texample_sentence\n"
                                          << "verbs_0001\ttraer\t\tVerb\t{Tráeme} agua.\n"
                                          << "verbs_0002\tsentarse\t\tVerb\t{Siéntese}.\n";
    std::ofstream(level / "gaps" / "01_verbs.tsv") << "id\tsentence\n"
                                                   << "verbs_0001\t¿Me {traes} agua?\n"
                                                   << "verbs_0001\tTe {traigo} agua.\n";
    const LevelLoadResult result = loadLevel(folder.path(), "es", "A1");
    CHECK(result.errors.empty());
    CHECK_EQ(result.chapters.size(), 1u);  // the gaps folder is no chapter
    const auto& extra = result.chapters.at(0).extraGapSentences;
    CHECK_EQ(extra.size(), 1u);
    CHECK(extra.at("verbs_0001") == std::vector<std::string>({"¿Me {traes} agua?", "Te {traigo} agua."}));
    CHECK(extra.find("verbs_0002") == extra.end());
}

void testMissingGapFileMeansNoExtraSentences() {
    const LevelLoadResult result = loadLevel(kData, "es", "A1");
    CHECK(result.errors.empty());
    CHECK(result.chapters.at(0).extraGapSentences.empty());
}

void testBrokenGapFileAndUnknownIdAreReported() {
    test_support::TempDir folder;
    const auto level = folder.path() / "es" / "A1";
    std::filesystem::create_directories(level / "gaps");
    std::ofstream(level / "01_verbs.tsv") << "id\tword\tcontext\thint\texample_sentence\n"
                                          << "verbs_0001\ttraer\t\tVerb\t{Tráeme} agua.\n";
    std::ofstream(level / "02_food.tsv") << "id\tword\tcontext\thint\texample_sentence\n"
                                         << "food_0001\tel pan\t\tmaskulin\tEl {pan}.\n";
    std::ofstream(level / "gaps" / "01_verbs.tsv") << "id\tsentence\nverbs_0009\tTe {traigo} agua.\n";
    std::ofstream(level / "gaps" / "02_food.tsv") << "id\tword\n";
    const LevelLoadResult result = loadLevel(folder.path(), "es", "A1");
    CHECK_EQ(result.chapters.size(), 2u);  // both chapters still load
    CHECK_EQ(result.errors.size(), 2u);
    CHECK(result.errors.at(0).find("id verbs_0009 is not in the chapter") != std::string::npos);
    CHECK(result.errors.at(1).find("02_food.tsv:1:") != std::string::npos);
}

// The shipped word lists (master and every target language) must load in the program exactly as
// the validator sees them.
void checkShippedLanguage(const std::filesystem::path& data, const std::string& language) {
    CHECK(!availableLevels(data, language).empty());
    for (const std::string& level : availableLevels(data, language)) {
        const LevelLoadResult result = loadLevel(data, language, level);
        CHECK(result.errors.empty());
        std::size_t files = 0;
        for (const auto& entry : std::filesystem::directory_iterator(data / language / level)) {
            if (entry.path().extension() == ".tsv") ++files;
        }
        CHECK_EQ(result.chapters.size(), files);  // no file was skipped as empty or invalid
        for (const Chapter& chapter : result.chapters) {
            CHECK(!chapter.terms.empty());
        }
    }
}

void testShippedMasterListLoads() {
    const std::filesystem::path data = VT_DATA_DIR;
    checkShippedLanguage(data, "de");
    const TargetLanguagesLoad targets = loadTargetLanguages(data, "de");
    CHECK(targets.errors.empty());
    for (const LanguageProfile& profile : targets.profiles) {
        checkShippedLanguage(data, profile.code);
    }
}

} // namespace

int main() {
    testShippedMasterListLoads();
    testContextColumnIsRead();
    testTopicFromFileName();
    testAvailableLevelsInCefrOrder();
    testLoadLevelSkipsEmptyFilesAndKeepsOrder();
    testLoadLevelReadsTerms();
    testMissingLevelIsEmpty();
    testInvalidFileIsReportedAndSkipped();
    testExtraGapSentencesAreAttached();
    testMissingGapFileMeansNoExtraSentences();
    testBrokenGapFileAndUnknownIdAreReported();
    return test_support::summary();
}
