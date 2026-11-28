// Tests for src/Storage/MyWordsStore.*
#include "Storage/MyWordsStore.h"
#include "test_support.h"

#include <fstream>

namespace {

void writeRaw(const std::filesystem::path& path, const std::string& content) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << content;
}

void testEmptyRootLoadsNothing() {
    test_support::TempDir root;
    const MyWordsLoad load = loadMyWordsData(root.path(), "es");
    CHECK(load.ok);
    CHECK(load.data.words.empty());
    CHECK(load.data.foreignToGerman.empty());
    CHECK(load.data.germanToForeign.empty());
    CHECK_EQ(load.data.language, std::string("es"));
}

void testSaveAndReloadWordsAndBothDirections() {
    test_support::TempDir root;
    MyWordsData data;
    data.language = "es";
    data.words = {{"custom_0001", "el perro", "der Hund", "Haustier", "", ""}};
    data.progressFor(Direction::ForeignToGerman)["custom_0001"] = 4;
    data.progressFor(Direction::GermanToForeign)["custom_0001"] = 1;

    CHECK(saveMyWordsList(root.path(), data));
    CHECK(saveMyWordsProgress(root.path(), data, Direction::ForeignToGerman));
    CHECK(saveMyWordsProgress(root.path(), data, Direction::GermanToForeign));
    CHECK(std::filesystem::exists(root.path() / "user" / "my_words_es.tsv"));
    CHECK(std::filesystem::exists(root.path() / "progress" / "es_de.tsv"));
    CHECK(std::filesystem::exists(root.path() / "progress" / "de_es.tsv"));

    const MyWordsLoad load = loadMyWordsData(root.path(), "es");
    CHECK(load.ok);
    CHECK_EQ(load.data.words.size(), 1u);
    CHECK_EQ(boxOf(load.data.foreignToGerman, "custom_0001"), 4);
    CHECK_EQ(boxOf(load.data.germanToForeign, "custom_0001"), 1);
}

void testProgressOfOtherIdsIsKept() {
    test_support::TempDir root;
    writeRaw(root.path() / "progress" / "es_de.tsv", "id\tbox\nfamily_0001\t5\n");  // Level Mode entry
    MyWordsLoad load = loadMyWordsData(root.path(), "es");
    CHECK(load.ok);
    load.data.foreignToGerman["custom_0001"] = 2;
    CHECK(saveMyWordsProgress(root.path(), load.data, Direction::ForeignToGerman));

    const MyWordsLoad again = loadMyWordsData(root.path(), "es");
    CHECK_EQ(boxOf(again.data.foreignToGerman, "family_0001"), 5);
    CHECK_EQ(boxOf(again.data.foreignToGerman, "custom_0001"), 2);
}

void testInvalidFilesAreCollected() {
    test_support::TempDir root;
    writeRaw(root.path() / "progress" / "de_es.tsv", "id\tbox\ncustom_0001\t8\n");
    writeRaw(root.path() / "user" / "my_words_es.tsv", "wrong header\n");
    const MyWordsLoad load = loadMyWordsData(root.path(), "es");
    CHECK(!load.ok);
    CHECK_EQ(load.errors.size(), 2u);
}

} // namespace

int main() {
    testEmptyRootLoadsNothing();
    testSaveAndReloadWordsAndBothDirections();
    testProgressOfOtherIdsIsKept();
    testInvalidFilesAreCollected();
    return test_support::summary();
}
