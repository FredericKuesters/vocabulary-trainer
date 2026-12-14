// Tests for src/Engine/Grammar.* and src/Storage/GrammarFiles.*
#include "Engine/Grammar.h"
#include "Storage/GrammarFiles.h"
#include "test_support.h"

#include <fstream>
#include <tuple>

namespace {

namespace fs = std::filesystem;

const std::string kPack =
    "key\tvalue\ntitle\tser und estar\nrule\tZwei Verben.\n"
    "mistake\tEstoy profesora.\ncorrection\tSoy profesora.\nforms_header\tser | estar\n"
    "key_words\tbasic_verbs_0001 | basic_verbs_0002\n";
const std::string kForms = "label\tforms\nyo\tsoy | estoy\ntú\teres | estás\n";
const std::string kHeader = "id\tstage\tprompt\tcue\tchoices\tanswer\ttranslation\texplanation\twords\n";
const std::string kExercises =
    kHeader +
    "ser_estar_0001\texample\t{Soy} de Alemania.\t\t\t\tIch bin aus Deutschland.\t\tbasic_verbs_0001\n"
    "ser_estar_0002\trecognize\tAna {es} simpática.\t\tes | está\t\tAna ist nett.\tEigenschaft → ser\t"
    "basic_verbs_0001 | appearance_character_0016\n"
    "ser_estar_0003\tcomplete\tTú {eres} mi amigo.\tser\t\t\tDu bist mein Freund.\ttú → eres\tpeople_0013\n"
    "ser_estar_0004\tapply\tIch bin Lehrerin.\t\t\tSoy profesora. | Yo soy profesora.\t\tyo → soy\t"
    "school_0004\n";

fs::path writePack(const fs::path& root, const std::string& folder, const std::string& pack,
                   const std::string& exercises, const std::string& forms = kForms) {
    const fs::path dir = root / "es" / "A1" / kGrammarFolderName / folder;
    fs::create_directories(dir);
    if (!pack.empty()) std::ofstream(dir / "pack.tsv") << pack;
    if (!forms.empty()) std::ofstream(dir / "forms.tsv") << forms;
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
    CHECK_EQ(pack.correction, std::string("Soy profesora."));
    CHECK(pack.formsHeader == std::vector<std::string>({"ser", "estar"}));
    CHECK(pack.keyWords == std::vector<std::string>({"basic_verbs_0001", "basic_verbs_0002"}));
    CHECK_EQ(pack.forms.size(), 2u);
    CHECK_EQ(pack.forms.at(1).label, std::string("tú"));
    CHECK(pack.forms.at(1).forms == std::vector<std::string>({"eres", "estás"}));
    CHECK_EQ(pack.exercises.at(1).translation, std::string("Ana ist nett."));
    CHECK_EQ(pack.exercises.at(1).explanation, std::string("Eigenschaft → ser"));
    CHECK(pack.exercises.at(1).words == std::vector<std::string>({"basic_verbs_0001", "appearance_character_0016"}));
    CHECK_EQ(packRuleName(pack.folder), std::string("ser_estar"));
    CHECK_EQ(packRuleName("ser"), std::string("ser"));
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
        {"key\tvalue\ntitle\tA\n", "key 'rule' is missing or empty"},
        {kPack + "title\tB\n", "key 'title' appears twice"},
        {kPack + "chapter\tpeople\n", "unknown key 'chapter'"},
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

void testFormsTable() {
    const std::string noHeader = "key\tvalue\ntitle\tA\nrule\tR\nmistake\tM\ncorrection\tC\n";
    const std::vector<std::tuple<std::string, std::string, std::string>> cases = {
        {kPack, "", "forms.tsv: file is missing (pack.tsv has forms_header)"},
        {noHeader, kForms, "forms.tsv: pack.tsv needs forms_header"},
        {kPack, "label\tforms\nyo\tsoy\n", "row 'yo' needs 2 forms"},
        {kPack, "label\tforms\n", "forms.tsv: no rows"},
    };
    for (const auto& [pack, forms, error] : cases) {
        test_support::TempDir root;
        writePack(root.path(), "02_ser_estar", pack, kExercises, forms);
        const GrammarLoad load = loadGrammarPacks(root.path(), "es", "A1");
        CHECK(load.packs.empty());
        CHECK(hasError(load, error));
    }
    test_support::TempDir root;  // a pack without a table
    writePack(root.path(), "02_ser_estar", noHeader, kExercises, "");
    const GrammarLoad load = loadGrammarPacks(root.path(), "es", "A1");
    CHECK(load.errors.empty());
    CHECK(load.packs.at(0).forms.empty());
}

void testInvalidExercises() {
    const std::vector<std::pair<std::string, std::string>> cases = {
        {kHeader + "x_0001\tread\tSatz.\t\t\t\t\t\t\n", "unknown stage 'read' (id x_0001)"},
        {kHeader, "no exercises"},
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
    testFormsTable();
    testInvalidExercises();
    testShippedPacksLoad();
    return test_support::summary();
}
