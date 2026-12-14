// Tests for src/Engine/GrammarQuiz.* and the grammar part of src/Storage/LevelStore.*
#include "Engine/GrammarQuiz.h"
#include "Storage/LevelStore.h"
#include "Storage/ProgressFile.h"
#include "test_profiles.h"
#include "test_support.h"

#include <algorithm>
#include <fstream>
#include <set>

namespace {

namespace fs = std::filesystem;

const LanguageProfile kSpanish = test_profiles::shipped("es");

GrammarExercise exercise(const std::string& id, GrammarStage stage, const std::string& prompt,
                         std::vector<std::string> words, std::vector<std::string> choices = {},
                         const std::string& answer = "") {
    return GrammarExercise{id, stage, prompt, "", std::move(choices), answer, "Übersetzung.", "Grund", std::move(words)};
}

// Words: w_1 ... w_5 (w_5 only in one exercise).
GrammarPack serEstar() {
    GrammarPack pack;
    pack.level = "A1";
    pack.folder = "02_ser_estar";
    pack.title = "ser und estar";
    pack.formsHeader = {"ser", "estar"};
    pack.forms = {{"yo", {"soy", "estoy"}}, {"tú", {"eres", "estás"}}, {"él", {"es", "está"}},
                  {"nosotros", {"somos", "estamos"}}, {"ellos", {"son", "están"}}};
    pack.exercises = {
        exercise("se_0001", GrammarStage::Example, "{Soy} de Alemania.", {"w_1"}),
        exercise("se_0002", GrammarStage::Apply, "Wo ist das Hotel?", {"w_2", "w_1"}, {}, "¿Dónde está el hotel?"),
        exercise("se_0003", GrammarStage::Complete, "Tú {eres} mi amigo.", {"w_3"}),
        exercise("se_0004", GrammarStage::Recognize, "Ana {es} simpática.", {"w_4"}, {"es", "está"}),
        exercise("se_0005", GrammarStage::Complete, "Nosotros habl{amos} y {somos | estamos} aquí.", {"w_1"}),
        exercise("se_0006", GrammarStage::Recognize, "¿Dónde {está} el banco?", {"w_5"}, {"es", "está"}),
        exercise("se_0007", GrammarStage::Apply, "Ich bin Lehrerin.", {"w_1"}, {}, "Soy profesora. | Yo soy profesora."),
    };
    return pack;
}

LevelChapter chapter(const std::string& topic, const std::vector<std::string>& ids) {
    LevelChapter result{"A1", topic, {}, {}};
    for (const std::string& id : ids) {
        result.targetTerms.push_back(Term{id, "x", "", "{x}.", ""});
        result.nativeTerms.push_back(Term{id, "y", "", "y.", ""});
    }
    return result;
}

void testKeyWordsAndPositions() {
    CHECK_EQ(grammarProgressKey("es"), std::string("es_grammar"));
    const GrammarPack pack = serEstar();
    CHECK(packWords(pack) == std::vector<std::string>({"w_1", "w_2", "w_3", "w_4", "w_5"}));
    const LevelChain chain = {chapter("a", {"w_1", "w_2"}), chapter("b", {"x"}), chapter("c", {"w_3", "w_4"}),
                              chapter("d", {"w_5"})};
    const WordPositions positions = wordPositions(chain);
    CHECK_EQ(positions.at("w_3"), 3u);
    // 5 words, 80 % = 4 introduced: w_1, w_2 (1), w_3, w_4 (3) -> chapter 3
    CHECK(packHomePosition(pack, positions) == std::optional<std::size_t>(3));
    const std::vector<GrammarPack> packs = {pack};
    CHECK_EQ(packsAt(packs, 3, positions).size(), 1u);
    CHECK(packsAt(packs, 1, positions).empty());
    // too many unknown words: never appears
    const LevelChain small = {chapter("a", {"w_1", "w_2", "w_3"})};
    CHECK(!packHomePosition(pack, wordPositions(small)).has_value());
}

void testUnlockingByLearnedWords() {
    const GrammarPack pack = serEstar();
    const ProgressMap esDe{{"w_1", 1}, {"w_2", 2}, {"w_3", 0}};
    const ProgressMap deEs{{"w_3", 1}, {"w_4", 3}};
    CHECK(learnedWordShare(pack, esDe, {}) == 0.4);
    CHECK(learnedWordShare(pack, esDe, deEs) == 0.8);  // the better direction per word
    CHECK(learnedWordShare(GrammarPack{}, esDe, deEs) == 0.0);

    CHECK(isPackUnlocked(pack, true, 0.8, true, {}));
    CHECK(!isPackUnlocked(pack, true, 0.79, true, {}));
    CHECK(!isPackUnlocked(pack, false, 1.0, true, {}));             // its chapter is still locked
    CHECK(!isPackUnlocked(pack, true, 1.0, false, {}));             // a key word is not learned yet
    CHECK(isPackUnlocked(pack, false, 0.0, false, {{"se_0003", 0}}));  // practised once: stays unlocked
    CHECK(isPackUnlocked(pack, false, 0.0, false, {{"ser_estar_form_1_1", 2}}));
    CHECK(!isPackUnlocked(pack, false, 0.0, false, {{"se_0001", 3}}));  // examples have no box
    CHECK(wasPractised(pack, {{"se_0002", 0}}));
    CHECK(!wasPractised(pack, {}));
}

void testKeyWords() {
    GrammarPack pack = serEstar();  // words w_1 ... w_5
    const LevelChain chain = {chapter("a", {"w_1", "w_2"}), chapter("b", {"x"}), chapter("c", {"w_3", "w_4"}),
                              chapter("d", {"w_5", "k_1"})};
    const WordPositions positions = wordPositions(chain);
    CHECK(packHomePosition(pack, positions) == std::optional<std::size_t>(3));
    pack.keyWords = {"w_1"};  // an early key word changes nothing
    CHECK(packHomePosition(pack, positions) == std::optional<std::size_t>(3));
    pack.keyWords = {"w_1", "k_1"};  // a later key word moves the pack
    CHECK(packHomePosition(pack, positions) == std::optional<std::size_t>(4));
    pack.keyWords = {"unknown"};
    CHECK(!packHomePosition(pack, positions).has_value());

    pack.keyWords = {"w_1", "k_1"};
    CHECK(!keyWordsLearned(pack, {{"w_1", 2}}, {}));
    CHECK(keyWordsLearned(pack, {{"w_1", 2}}, {{"k_1", 1}}));  // the better direction per word
    CHECK(keyWordsLearned(serEstar(), {}, {}));               // no key words
}

void testFormsTableItems() {
    const GrammarPack pack = serEstar();
    const std::vector<FormItem> items = formItems(pack);
    CHECK_EQ(items.size(), 10u);
    CHECK_EQ(items.at(3).id, std::string("ser_estar_form_2_2"));
    CHECK_EQ(items.at(3).column, std::string("estar"));
    CHECK_EQ(items.at(3).label, std::string("tú"));
    CHECK_EQ(items.at(3).answer, std::string("estás"));
    for (unsigned seed = 0; seed < 10; ++seed) {
        std::mt19937 random(seed);
        FormItem item = items.at(3);
        item.choices = formChoices(pack, item, random);
        CHECK_EQ(item.choices.size(), kFormChoiceCount);
        CHECK_EQ(std::set<std::string>(item.choices.begin(), item.choices.end()).size(), kFormChoiceCount);
        for (const std::string& choice : item.choices) {
            CHECK(choice == "estoy" || choice == "estás" || choice == "está" || choice == "estamos" || choice == "están");
        }
        const std::size_t right = static_cast<std::size_t>(
            std::find(item.choices.begin(), item.choices.end(), "estás") - item.choices.begin());
        CHECK(isCorrectFormChoice(item, right));
        CHECK(!isCorrectFormChoice(item, (right + 1) % kFormChoiceCount));
        CHECK(!isCorrectFormChoice(item, 9));
    }
    CHECK(formItems(GrammarPack{}).empty());
}

void testPracticeIdsAndPercent() {
    const GrammarPack pack = serEstar();
    const std::vector<std::string> ids = practiceIds(pack);
    CHECK_EQ(ids.size(), 16u);  // 10 forms + 6 exercises, no examples
    CHECK_EQ(ids.front(), std::string("ser_estar_form_1_1"));
    CHECK_EQ(ids.back(), std::string("se_0007"));
    CHECK(packPercent(pack, {}) == 0.0);
    ProgressMap progress;
    for (const std::string& id : ids) progress[id] = 6;
    CHECK(packPercent(pack, progress) == 100.0);
}

void testRoundHasAtMostFourFormsFirst() {
    const GrammarPack pack = serEstar();
    for (unsigned seed = 0; seed < 10; ++seed) {
        std::mt19937 random(seed);
        const std::vector<GrammarTask> round = grammarRound(pack, {}, random);
        CHECK_EQ(round.size(), 10u);  // 4 forms + all 6 exercises
        std::size_t forms = 0;
        for (const GrammarTask& task : round) forms += task.form ? 1 : 0;
        CHECK_EQ(forms, kMaxFormsPerRound);
        for (std::size_t i = 0; i < 4; ++i) CHECK(round.at(i).form.has_value());
        CHECK(round.at(4).exercise->stage == GrammarStage::Recognize);
        CHECK(round.back().exercise->stage == GrammarStage::Apply);
        CHECK_EQ(round.at(0).form->choices.size(), kFormChoiceCount);
    }
    // lowest boxes first inside each part
    ProgressMap progress;
    for (const std::string& id : practiceIds(pack)) progress[id] = 3;
    progress["ser_estar_form_5_2"] = 0;
    progress["se_0002"] = 0;
    std::mt19937 random(4);
    const std::vector<GrammarTask> round = grammarRound(pack, progress, random);
    CHECK(std::any_of(round.begin(), round.end(), [](const GrammarTask& t) { return t.id() == "ser_estar_form_5_2"; }));
    CHECK(std::any_of(round.begin(), round.end(), [](const GrammarTask& t) { return t.id() == "se_0002"; }));
}

void testRecognizeAndComplete() {
    const GrammarPack pack = serEstar();
    CHECK(isCorrectRecognizeChoice(pack.exercises[3], 0));
    CHECK(!isCorrectRecognizeChoice(pack.exercises[3], 1));
    CHECK(!isCorrectRecognizeChoice(pack.exercises[3], 2));
    const GrammarExercise& two = pack.exercises[4];
    CHECK(checkComplete(two, {"amos", "estamos"}, kSpanish).overall == AnswerResult::Correct);
    const CompleteResult half = checkComplete(two, {"amos", "son"}, kSpanish);
    CHECK(half.overall == AnswerResult::Wrong);
    CHECK(half.gaps.at(0) == AnswerResult::Correct);
    CHECK(half.gaps.at(1) == AnswerResult::Wrong);
    CHECK(checkComplete(two, {"amos"}, kSpanish).overall == AnswerResult::Wrong);
    CHECK(checkComplete(pack.exercises[2], {"eres"}, kSpanish).overall == AnswerResult::Correct);
}

std::string marks(const std::vector<MarkedWord>& words) {
    std::string text;
    for (const MarkedWord& w : words) text += (text.empty() ? "" : " ") + w.before + (w.marked ? "[" + w.text + "]" : w.text) + w.after;
    return text;
}

void testApplyCheckAndMarkedWords() {
    const GrammarPack pack = serEstar();
    const GrammarExercise& hotel = pack.exercises[1];
    CHECK(checkApply(hotel, "dónde está el hotel", kSpanish) == AnswerResult::Correct);
    CHECK(checkApply(hotel, "donde esta el hotel", kSpanish) == AnswerResult::AlmostCorrect);
    CHECK(checkApply(hotel, "", kSpanish) == AnswerResult::Wrong);

    const ApplyFeedback wrong = compareApply(hotel, "¿Dónde es el hotel?", kSpanish);
    CHECK(wrong.result == AnswerResult::Wrong);
    CHECK_EQ(marks(wrong.answer), std::string("Dónde [es] el hotel"));
    CHECK_EQ(marks(wrong.solution), std::string("¿Dónde [está] el hotel?"));

    const ApplyFeedback accents = compareApply(hotel, "donde está el hotel", kSpanish);
    CHECK_EQ(marks(accents.answer), std::string("[donde] está el hotel"));
    CHECK_EQ(marks(accents.solution), std::string("¿[Dónde] está el hotel?"));

    const ApplyFeedback missing = compareApply(hotel, "dónde el hotel", kSpanish);
    CHECK_EQ(marks(missing.solution), std::string("¿Dónde [está] el hotel?"));

    // the closest of the solutions is used
    const ApplyFeedback teacher = compareApply(pack.exercises[6], "yo es profesora", kSpanish);
    CHECK_EQ(marks(teacher.answer), std::string("yo [es] profesora"));
    CHECK_EQ(marks(teacher.solution), std::string("Yo [soy] profesora."));
    const ApplyFeedback empty = compareApply(hotel, "", kSpanish);
    CHECK(empty.answer.empty());
    CHECK_EQ(marks(empty.solution), std::string("¿[Dónde] [está] [el] [hotel]?"));
}

// ---------- storage ----------

const fs::path kChainData = fs::path(VT_FIXTURE_DIR) / "chain" / "data";

void installPack(const fs::path& root) {
    const fs::path dir = root / "data" / "es" / "A1" / "grammar" / "01_articles";
    fs::create_directories(dir);
    std::ofstream(dir / "pack.tsv") << "key\tvalue\ntitle\tArtikel\nrule\tR.\nmistake\tM.\ncorrection\tC.\n";
    std::ofstream(dir / "exercises.tsv")
        << "id\tstage\tprompt\tcue\tchoices\tanswer\ttranslation\texplanation\twords\n"
           "articles_0001\trecognize\t{La} madre.\t\tEl | La\t\tDie Mutter.\tfeminin\tfamily_0001\n";
}

void testLevelDataLoadsPacksAndGrammarProgress() {
    test_support::TempDir root;
    fs::copy(kChainData, root.path() / "data", fs::copy_options::recursive);
    installPack(root.path());
    fs::create_directories(root.path() / "progress");
    std::ofstream(root.path() / "progress" / "es_grammar.tsv") << "id\tbox\narticles_0001\t2\n";
    std::ofstream(root.path() / "progress" / "de_es.tsv") << "id\tbox\nfamily_0001\t3\n";

    LevelLoad load = loadLevelData(root.path(), "es", "de", Direction::TargetToNative);
    CHECK(load.ok);
    CHECK_EQ(load.data.grammarPacks.size(), 1u);
    const GrammarPack& pack = load.data.grammarPacks.at(0);
    CHECK_EQ(boxOf(load.data.grammarProgress, "articles_0001"), 2);
    CHECK(packHomePosition(pack, wordPositions(load.data.chain)) == std::optional<std::size_t>(1));
    CHECK(learnedWordShare(pack, load.data.progress, load.data.otherProgress) == 1.0);

    load.data.grammarProgress["articles_0001"] = 3;
    CHECK(saveGrammarProgress(root.path(), load.data));
    CHECK_EQ(boxOf(loadProgressFile(root.path() / "progress" / "es_grammar.tsv").progress, "articles_0001"), 3);
}

void testBrokenGrammarFilesAndOtherDirection() {
    test_support::TempDir root;
    fs::copy(kChainData, root.path() / "data", fs::copy_options::recursive);
    installPack(root.path());
    fs::create_directories(root.path() / "data" / "es" / "A1" / "grammar" / "02_broken");
    fs::create_directories(root.path() / "progress");
    std::ofstream(root.path() / "progress" / "de_es.tsv") << "broken\n";

    const LevelLoad other = loadLevelData(root.path(), "es", "de", Direction::TargetToNative);
    CHECK(other.ok);  // the other direction is only read: a warning, no block
    CHECK(other.data.otherProgress.empty());
    CHECK_EQ(other.data.grammarPacks.size(), 1u);
    std::size_t warnings = 0;
    for (const std::string& warning : other.warnings) {
        if (warning.find("ignored for grammar unlocking") != std::string::npos) ++warnings;
        if (warning.find("02_broken/pack.tsv: file is missing") != std::string::npos) ++warnings;
    }
    CHECK_EQ(warnings, 2u);

    std::ofstream(root.path() / "progress" / "es_grammar.tsv") << "broken\n";
    CHECK(!loadLevelData(root.path(), "es", "de", Direction::TargetToNative).ok);  // never overwritten
}

void testShippedPacksAppearInAChapter() {
    const LevelLoad load = loadLevelData(fs::path(VT_DATA_DIR).parent_path(), "es", "de", Direction::TargetToNative);
    CHECK(!load.data.grammarPacks.empty());
    const WordPositions positions = wordPositions(load.data.chain);
    for (const GrammarPack& pack : load.data.grammarPacks) {
        CHECK(packHomePosition(pack, positions).has_value());
        CHECK(!practiceIds(pack).empty());
    }
}

} // namespace

int main() {
    testKeyWordsAndPositions();
    testUnlockingByLearnedWords();
    testKeyWords();
    testFormsTableItems();
    testPracticeIdsAndPercent();
    testRoundHasAtMostFourFormsFirst();
    testRecognizeAndComplete();
    testApplyCheckAndMarkedWords();
    testLevelDataLoadsPacksAndGrammarProgress();
    testBrokenGrammarFilesAndOtherDirection();
    testShippedPacksAppearInAChapter();
    return test_support::summary();
}
