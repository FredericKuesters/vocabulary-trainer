// Tests for src/Engine/Grammar.* and src/Storage/GrammarFiles.*
#include "Engine/Grammar.h"
#include "Storage/GrammarFiles.h"
#include "test_support.h"

#include <fstream>

namespace {

namespace fs = std::filesystem;

const std::string kPack =
    "key\tvalue\ntitle\tser und estar\nchapter\tpeople\norder\t2\nrule\tZwei Verben.\n"
    "mistake\tEstoy profesora.\ncorrection\tSoy profesora.\n";
const std::string kExercises =
    "id\tstage\tprompt\tcue\tchoices\tanswer\n"
    "ser_estar_0001\texample\t{Soy} de Alemania.\t\t\tIch bin aus Deutschland.\n"
    "ser_estar_0002\trecognize\tAna {es} simpática.\t\tes | está\t\n"
    "ser_estar_0003\tcomplete\tTú {eres} mi amigo.\tser\t\t\n"
    "ser_estar_0004\tapply\tIch bin Lehrerin.\t\t\tSoy profesora. | Yo soy profesora.\n";

fs::path writePack(const fs::path& root, const std::string& folder, const std::string& pack,
                   const std::string& exercises) {
    const fs::path dir = root / "es" / "A1" / kGrammarFolderName / folder;
    fs::create_directories(dir);
    if (!pack.empty()) std::ofstream(dir / "pack.tsv") << pack;
    if (!exercises.empty()) std::ofstream(dir / "exercises.tsv") << exercises;
    return dir;
}

bool hasError(const GrammarLoad& load, const std::string& part) {
    for (const std::string& error : load.errors) {
        if (error.find(part) != std::string::npos) return true;
    }
    return false;
}

void testStageNames() {
    CHECK(parseGrammarStage("example") == GrammarStage::Example);
    CHECK(parseGrammarStage("recognize") == GrammarStage::Recognize);
    CHECK(parseGrammarStage("complete") == GrammarStage::Complete);
    CHECK(parseGrammarStage("apply") == GrammarStage::Apply);
    CHECK(!parseGrammarStage("Apply").has_value());
    CHECK(!parseGrammarStage("").has_value());
    CHECK_EQ(grammarStageName(GrammarStage::Complete), std::string("complete"));
}

void testValidPackLoads() {
    test_support::TempDir root;
    writePack(root.path(), "02_ser_estar", kPack, kExercises);
    const GrammarLoad load = loadGrammarPacks(root.path(), "es", "A1");
    CHECK(load.errors.empty());
    CHECK_EQ(load.packs.size(), 1u);
    const GrammarPack& pack = load.packs.at(0);
    CHECK_EQ(pack.level, std::string("A1"));
    CHECK_EQ(pack.folder, std::string("02_ser_estar"));
    CHECK_EQ(pack.title, std::string("ser und estar"));
    CHECK_EQ(pack.chapter, std::string("people"));
    CHECK_EQ(pack.order, 2);
    CHECK_EQ(pack.correction, std::string("Soy profesora."));
    CHECK_EQ(pack.exercises.size(), 4u);
    CHECK(pack.exercises.at(1).stage == GrammarStage::Recognize);
    CHECK(pack.exercises.at(1).choices == std::vector<std::string>({"es", "está"}));
    CHECK_EQ(pack.exercises.at(2).cue, std::string("ser"));
    CHECK(pack.exercises.at(2).choices.empty());
    CHECK_EQ(pack.exercises.at(3).answer, std::string("Soy profesora. | Yo soy profesora."));
}

void testMissingGrammarFolderMeansNoPacks() {
    test_support::TempDir root;
    const GrammarLoad load = loadGrammarPacks(root.path(), "es", "A1");
    CHECK(load.packs.empty());
    CHECK(load.errors.empty());
}

void testPacksAreSortedAndBrokenOnesSkipped() {
    test_support::TempDir root;
    writePack(root.path(), "05_possessives", kPack, kExercises);
    writePack(root.path(), "02_ser_estar", kPack, kExercises);
    writePack(root.path(), "03_no_exercises", kPack, "");
    writePack(root.path(), "04_no_pack", "", kExercises);
    const GrammarLoad load = loadGrammarPacks(root.path(), "es", "A1");
    CHECK_EQ(load.packs.size(), 2u);
    CHECK_EQ(load.packs.at(0).folder, std::string("02_ser_estar"));
    CHECK_EQ(load.packs.at(1).folder, std::string("05_possessives"));
    CHECK_EQ(load.errors.size(), 2u);
    CHECK(hasError(load, "03_no_exercises/exercises.tsv: file is missing"));
    CHECK(hasError(load, "04_no_pack/pack.tsv: file is missing"));
}

void testInvalidPackInfo() {
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"key\tvalue\ntitle\tA\n", "key 'chapter' is missing or empty"},
        {kPack + "title\tB\n", "key 'title' appears twice"},
        {kPack + "level\tA1\n", "unknown key 'level'"},
        {"key\tvalue\ntitle\tA\nchapter\tpeople\norder\t7\nrule\tR\nmistake\tM\ncorrection\tC\n",
         "order must be a number from 1 to 6"},
        {"key\tvalue\ntitle\tA\nchapter\tpeople\norder\t0\nrule\tR\nmistake\tM\ncorrection\tC\n",
         "order must be a number from 1 to 6"},
        {"key\tvalue\ntitle\tA\nchapter\tpeople\norder\tzwei\nrule\tR\nmistake\tM\ncorrection\tC\n",
         "order must be a number from 1 to 6"},
        {"name\tvalue\n", "pack.tsv:1:"},
    };
    for (const auto& [pack, error] : cases) {
        test_support::TempDir root;
        writePack(root.path(), "02_ser_estar", pack, kExercises);
        const GrammarLoad load = loadGrammarPacks(root.path(), "es", "A1");
        CHECK(load.packs.empty());
        CHECK(hasError(load, error));
    }
}

void testInvalidExercises() {
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"id\tstage\tprompt\tcue\tchoices\tanswer\nx_0001\tread\tSatz.\t\t\t\n", "unknown stage 'read' (id x_0001)"},
        {"id\tstage\tprompt\tcue\tchoices\tanswer\n", "no exercises"},
        {"id\tstage\tprompt\n", "exercises.tsv:1:"},
    };
    for (const auto& [exercises, error] : cases) {
        test_support::TempDir root;
        writePack(root.path(), "02_ser_estar", kPack, exercises);
        const GrammarLoad load = loadGrammarPacks(root.path(), "es", "A1");
        CHECK(load.packs.empty());
        CHECK(hasError(load, error));
    }
}

void testShippedPacksLoad() {
    const fs::path data = VT_DATA_DIR;
    const GrammarLoad load = loadGrammarPacks(data, "es", "A1");
    CHECK(load.errors.empty());
    CHECK(!load.packs.empty());
    CHECK(loadGrammarPacks(data, "de", "A1").packs.empty());  // the native language has no packs
}

} // namespace

int main() {
    testStageNames();
    testValidPackLoads();
    testMissingGrammarFolderMeansNoPacks();
    testPacksAreSortedAndBrokenOnesSkipped();
    testInvalidPackInfo();
    testInvalidExercises();
    testShippedPacksLoad();
    return test_support::summary();
}
