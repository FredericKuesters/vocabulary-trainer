// Tests for the legacy file format in src/Storage/LegacyCardFile.*
#include "Storage/LegacyCardFile.h"
#include "test_support.h"

#include <algorithm>
#include <fstream>

namespace {

void writeFile(const std::filesystem::path& path, const std::string& content) {
    std::ofstream file(path);
    file << content;
}

void testParseFiveFields() {
    const Card v = parseLegacyLine("casa#Haus#feminin#3#La casa es grande.");
    CHECK_EQ(v.foreignWord, std::string("casa"));
    CHECK_EQ(v.translation, std::string("Haus"));
    CHECK_EQ(v.hint, std::string("feminin"));
    CHECK_EQ(v.box, 3);
    CHECK_EQ(v.exampleSentence, std::string("La casa es grande."));
}

void testParseFourFieldsGetsPlaceholderSentence() {
    const Card v = parseLegacyLine("perro#Hund#Tier#2");
    CHECK_EQ(v.foreignWord, std::string("perro"));
    CHECK_EQ(v.box, 2);
    CHECK_EQ(v.exampleSentence, kNoExampleSentence);
}

void testParseInvalidBoxBecomesBox1() {
    CHECK_EQ(parseLegacyLine("a#b#c#x#Satz").box, 1);
    CHECK_EQ(parseLegacyLine("a#b#c##Satz").box, 1);
    CHECK_EQ(parseLegacyLine("a#b#c#99999999999999#Satz").box, 1);  // out of range
}

void testParseBrokenLinesDoNotCrash() {
    const Card noSeparator = parseLegacyLine("nurText");
    CHECK(noSeparator.foreignWord.empty());
    CHECK_EQ(noSeparator.box, 1);

    const Card twoFields = parseLegacyLine("a#b");
    CHECK_EQ(twoFields.exampleSentence, std::string("b"));
    CHECK(twoFields.foreignWord.empty());

    const Card emptyLine = parseLegacyLine("");
    CHECK(emptyLine.foreignWord.empty());
}

void testHashInSentenceShiftsFields() {
    // Known limitation of the legacy format (fixed by the TSV format in M3).
    const Card v = parseLegacyLine("casa#Haus#Tipp#2#Satz # mit Raute");
    CHECK_EQ(v.exampleSentence, std::string(" mit Raute"));
    CHECK(v.foreignWord != "casa");
}

void testFormatAndParseRoundTrip() {
    Card v;
    v.foreignWord = "árbol";
    v.translation = "Baum";
    v.hint = "männlich";
    v.box = 6;
    v.exampleSentence = "El árbol es alto.";
    const std::string line = formatLegacyLine(v);
    CHECK_EQ(line, std::string("árbol#Baum#männlich#6#El árbol es alto."));

    const Card parsed = parseLegacyLine(line);
    CHECK_EQ(parsed.foreignWord, v.foreignWord);
    CHECK_EQ(parsed.translation, v.translation);
    CHECK_EQ(parsed.hint, v.hint);
    CHECK_EQ(parsed.box, v.box);
    CHECK_EQ(parsed.exampleSentence, v.exampleSentence);
}

void testSaveAndLoad() {
    test_support::TempDir folder;
    const std::string file = (folder.path() / "Spanisch.txt").string();

    Card a;
    a.foreignWord = "casa"; a.translation = "Haus"; a.hint = "t"; a.box = 2; a.exampleSentence = "s";
    Card b = a;
    b.foreignWord = "perro"; b.box = 5;
    CHECK(saveLegacyFile({a, b}, file));

    std::vector<Card> loaded;
    CHECK(loadLegacyFile(file, loaded));
    CHECK_EQ(loaded.size(), 2u);
    CHECK_EQ(loaded[1].foreignWord, std::string("perro"));
    CHECK_EQ(loaded[1].box, 5);

    CHECK(saveLegacyFile({}, file));  // empty list -> empty file
    CHECK(loadLegacyFile(file, loaded));
    CHECK(loaded.empty());
}

void testLoadSkipsEmptyLinesAndReplacesList() {
    test_support::TempDir folder;
    const auto file = folder.path() / "Spanisch.txt";
    writeFile(file, "\ncasa#Haus#t#1#s\n\nperro#Hund#t#2\n\n");

    std::vector<Card> cards(3);  // old content must be replaced
    CHECK(loadLegacyFile(file.string(), cards));
    CHECK_EQ(cards.size(), 2u);
    CHECK_EQ(cards[1].exampleSentence, kNoExampleSentence);
}

void testLoadMissingFileKeepsList() {
    test_support::TempDir folder;
    std::vector<Card> cards(2);
    CHECK(!loadLegacyFile((folder.path() / "gibtsnicht.txt").string(), cards));
    CHECK_EQ(cards.size(), 2u);
}

void testFindLanguageFiles() {
    test_support::TempDir folder;
    writeFile(folder.path() / "Spanisch.txt", "");
    writeFile(folder.path() / "Englisch.txt", "");
    writeFile(folder.path() / "CMakeCache.txt", "");
    writeFile(folder.path() / "notizen.md", "");
    std::filesystem::create_directory(folder.path() / "ordner.txt");

    std::vector<std::string> files = findLanguageFiles(folder.path());
    std::sort(files.begin(), files.end());
    CHECK(files == std::vector<std::string>({"Englisch.txt", "Spanisch.txt"}));

    test_support::TempDir emptyFolder;
    CHECK(findLanguageFiles(emptyFolder.path()).empty());
}

void testCreateEmptyLanguageFile() {
    test_support::TempDir folder;
    const auto file = folder.path() / "Polnisch.txt";
    CHECK(createEmptyLanguageFile(file.string()));
    CHECK(std::filesystem::exists(file));
    CHECK_EQ(std::filesystem::file_size(file), 0u);
    CHECK(!createEmptyLanguageFile((folder.path() / "fehlt" / "x.txt").string()));
}

} // namespace

int main() {
    testParseFiveFields();
    testParseFourFieldsGetsPlaceholderSentence();
    testParseInvalidBoxBecomesBox1();
    testParseBrokenLinesDoNotCrash();
    testHashInSentenceShiftsFields();
    testFormatAndParseRoundTrip();
    testSaveAndLoad();
    testLoadSkipsEmptyLinesAndReplacesList();
    testLoadMissingFileKeepsList();
    testFindLanguageFiles();
    testCreateEmptyLanguageFile();
    return test_support::summary();
}
