// Tests for src/Storage/ProgressFile.* and src/Storage/MyWordsFile.*
#include "Storage/MyWordsFile.h"
#include "Storage/ProgressFile.h"
#include "test_support.h"

#include <fstream>

namespace {

void writeRaw(const std::filesystem::path& path, const std::string& content) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << content;
}

// ---------- progress ----------

void testProgressPath() {
    CHECK(progressFilePath("/root", "es_de") == std::filesystem::path("/root/progress/es_de.tsv"));
}

void testProgressRoundTripAndMissingFile() {
    test_support::TempDir root;
    const auto path = progressFilePath(root.path(), "de_es");
    const ProgressLoadResult missing = loadProgressFile(path);
    CHECK(missing.ok);
    CHECK(missing.progress.empty());

    const ProgressMap progress = {{"food_0002", 6}, {"custom_0001", 0}, {"family_0001", 3}};
    CHECK(saveProgressFile(path, progress));
    const ProgressLoadResult loaded = loadProgressFile(path);
    CHECK(loaded.ok);
    CHECK(loaded.progress == progress);

    std::ifstream file(path);
    std::string header, first;
    std::getline(file, header);
    std::getline(file, first);
    CHECK_EQ(header, std::string("id\tbox"));
    CHECK_EQ(first, std::string("custom_0001\t0"));  // sorted by id
}

void testInvalidProgressIsReported() {
    test_support::TempDir root;
    const auto path = root.path() / "p.tsv";
    const std::string header = "id\tbox\n";
    const std::vector<std::string> bodies = {"a\t7\n", "a\t-1\n", "a\tx\n", "a\t\n", "\t3\n", "a\t1\na\t2\n", "a\t1 \n"};
    for (const std::string& body : bodies) {
        writeRaw(path, header + body);
        const ProgressLoadResult result = loadProgressFile(path);
        CHECK(!result.ok);
        CHECK(!result.error.empty());
    }
    writeRaw(path, "id\tlevel\n");
    CHECK(!loadProgressFile(path).ok);
}

// ---------- my words ----------

const std::string kHeader = "id\tes_word\tde_word\thint\tes_example\tde_example\n";

void testMyWordsHeaderAndPath() {
    CHECK(myWordsHeader("es", "de") ==
          std::vector<std::string>({"id", "es_word", "de_word", "hint", "es_example", "de_example"}));
    CHECK(myWordsHeader("xx", "de") ==
          std::vector<std::string>({"id", "xx_word", "de_word", "hint", "xx_example", "de_example"}));
    CHECK(myWordsFilePath("/root", "es", "de") == std::filesystem::path("/root/user/my_words_es_de.tsv"));
}

void testMyWordsRoundTrip() {
    test_support::TempDir root;
    const auto path = myWordsFilePath(root.path(), "es", "de");
    CHECK(loadMyWordsFile(path, "es", "de").ok);
    CHECK(loadMyWordsFile(path, "es", "de").words.empty());

    const std::vector<MyWord> words = {
        {"custom_0001", "el perro", "der Hund", "Haustier", "El perro duerme.", "Der Hund schläft."},
        {"custom_0003", "el coche | el carro", "das Auto | der Wagen", "", "", ""},
    };
    CHECK(saveMyWordsFile(path, "es", "de", words));
    const MyWordsLoadResult loaded = loadMyWordsFile(path, "es", "de");
    CHECK(loaded.ok);
    CHECK_EQ(loaded.words.size(), 2u);
    CHECK_EQ(loaded.words.at(1).nativeWord, std::string("das Auto | der Wagen"));
    CHECK_EQ(loaded.words.at(0).nativeExample, std::string("Der Hund schläft."));
}

void testSaveRejectsTabsInWords() {
    test_support::TempDir root;
    const auto path = myWordsFilePath(root.path(), "es", "de");
    CHECK(!saveMyWordsFile(path, "es", "de", {{"custom_0001", "el\tperro", "der Hund", "", "", ""}}));
    CHECK(!std::filesystem::exists(path));
}

void testInvalidMyWordsAreReported() {
    test_support::TempDir root;
    const auto path = myWordsFilePath(root.path(), "es", "de");
    const std::vector<std::string> bodies = {
        "food_0001\tel pan\tdas Brot\t\t\t\n",                                   // not a custom id
        "custom_0001\tel pan\tdas Brot\t\t\t\ncustom_0001\tel vino\tder Wein\t\t\t\n",  // duplicate
        "custom_0001\t\tdas Brot\t\t\t\n",                                        // foreign word empty
        "custom_0001\tel pan\t\t\t\t\n",                                          // German word empty
        "custom_0001\tel pan\tdas Brot\n",                                        // too few fields
    };
    for (const std::string& body : bodies) {
        writeRaw(path, kHeader + body);
        const MyWordsLoadResult result = loadMyWordsFile(path, "es", "de");
        CHECK(!result.ok);
        CHECK(result.words.empty());
    }
    writeRaw(path, "id\tfr_word\tde_word\thint\tfr_example\tde_example\n");
    CHECK(!loadMyWordsFile(path, "es", "de").ok);  // header of another language
}

} // namespace

int main() {
    testProgressPath();
    testProgressRoundTripAndMissingFile();
    testInvalidProgressIsReported();
    testMyWordsHeaderAndPath();
    testMyWordsRoundTrip();
    testSaveRejectsTabsInWords();
    testInvalidMyWordsAreReported();
    return test_support::summary();
}
