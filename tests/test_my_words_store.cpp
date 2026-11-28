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
    const MyWordsLoad load = loadMyWordsData(root.path(), "es", "de");
    CHECK(load.ok);
    CHECK(load.data.words.empty());
    CHECK(load.data.targetToNative.empty());
    CHECK(load.data.nativeToTarget.empty());
    CHECK_EQ(load.data.targetLanguage, std::string("es"));
    CHECK_EQ(load.data.nativeLanguage, std::string("de"));
}

void testSaveAndReloadWordsAndBothDirections() {
    test_support::TempDir root;
    MyWordsData data;
    data.targetLanguage = "es";
    data.nativeLanguage = "de";
    data.words = {{"custom_0001", "el perro", "der Hund", "Haustier", "", ""}};
    data.progressFor(Direction::TargetToNative)["custom_0001"] = 4;
    data.progressFor(Direction::NativeToTarget)["custom_0001"] = 1;

    CHECK(saveMyWordsList(root.path(), data));
    CHECK(saveMyWordsProgress(root.path(), data, Direction::TargetToNative));
    CHECK(saveMyWordsProgress(root.path(), data, Direction::NativeToTarget));
    CHECK(std::filesystem::exists(root.path() / "user" / "my_words_es_de.tsv"));
    CHECK(std::filesystem::exists(root.path() / "progress" / "es_de.tsv"));
    CHECK(std::filesystem::exists(root.path() / "progress" / "de_es.tsv"));

    const MyWordsLoad load = loadMyWordsData(root.path(), "es", "de");
    CHECK(load.ok);
    CHECK_EQ(load.data.words.size(), 1u);
    CHECK_EQ(boxOf(load.data.targetToNative, "custom_0001"), 4);
    CHECK_EQ(boxOf(load.data.nativeToTarget, "custom_0001"), 1);
}

void testProgressOfOtherIdsIsKept() {
    test_support::TempDir root;
    writeRaw(root.path() / "progress" / "es_de.tsv", "id\tbox\nfamily_0001\t5\n");  // Level Mode entry
    MyWordsLoad load = loadMyWordsData(root.path(), "es", "de");
    CHECK(load.ok);
    load.data.targetToNative["custom_0001"] = 2;
    CHECK(saveMyWordsProgress(root.path(), load.data, Direction::TargetToNative));

    const MyWordsLoad again = loadMyWordsData(root.path(), "es", "de");
    CHECK_EQ(boxOf(again.data.targetToNative, "family_0001"), 5);
    CHECK_EQ(boxOf(again.data.targetToNative, "custom_0001"), 2);
}

void testInvalidFilesAreCollected() {
    test_support::TempDir root;
    writeRaw(root.path() / "progress" / "de_es.tsv", "id\tbox\ncustom_0001\t8\n");
    writeRaw(root.path() / "user" / "my_words_es_de.tsv", "wrong header\n");
    const MyWordsLoad load = loadMyWordsData(root.path(), "es", "de");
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
