// Tests for src/Engine/GrammarQuiz.* and the grammar part of src/Storage/LevelStore.*
#include "Engine/GrammarQuiz.h"
#include "Storage/LevelStore.h"
#include "Storage/ProgressFile.h"
#include "test_profiles.h"
#include "test_support.h"

#include <fstream>
#include <set>

namespace {

namespace fs = std::filesystem;

const LanguageProfile kSpanish = test_profiles::shipped("es");

GrammarExercise exercise(const std::string& id, GrammarStage stage, const std::string& prompt,
                         std::vector<std::string> choices = {}, const std::string& answer = "") {
    return GrammarExercise{id, stage, prompt, "", std::move(choices), answer};
}

GrammarPack serEstar(int order = 2) {
    GrammarPack pack;
    pack.level = "A1";
    pack.folder = "02_ser_estar";
    pack.title = "ser und estar";
    pack.chapter = "people";
    pack.order = order;
    pack.exercises = {
        exercise("se_0001", GrammarStage::Example, "{Soy} de Alemania.", {}, "Ich bin aus Deutschland."),
        exercise("se_0002", GrammarStage::Apply, "Wo ist das Hotel?", {}, "¿Dónde está el hotel?"),
        exercise("se_0003", GrammarStage::Complete, "Tú {eres} mi amigo."),
        exercise("se_0004", GrammarStage::Recognize, "Ana {es} simpática.", {"es", "está"}),
        exercise("se_0005", GrammarStage::Complete, "Nosotros habl{amos} y {somos | estamos} aquí."),
        exercise("se_0006", GrammarStage::Recognize, "¿Dónde {está} el banco?", {"es", "está"}),
        exercise("se_0007", GrammarStage::Apply, "Ich bin Lehrerin.", {}, "Soy profesora. | Yo soy profesora."),
    };
    return pack;
}

LevelChapter chapter(const std::string& level, const std::string& topic, const std::vector<std::string>& ids) {
    LevelChapter result{level, topic, {}, {}};
    for (const std::string& id : ids) {
        result.targetTerms.push_back(Term{id, "x", "", "{x}.", ""});
        result.nativeTerms.push_back(Term{id, "y", "", "y.", ""});
    }
    return result;
}

void testKeyAndChapterOfPack() {
    CHECK_EQ(grammarProgressKey("es"), std::string("es_grammar"));
    const LevelChain chain = {chapter("A1", "greetings", {"g_1"}), chapter("A1", "people", {"p_1"}),
                              chapter("A2", "people", {"p_2"})};
    const GrammarPack pack = serEstar();
    CHECK(chapterOfPack(chain, pack) == &chain[1]);
    GrammarPack lost = pack;
    lost.chapter = "food";
    CHECK(chapterOfPack(chain, lost) == nullptr);
}

void testChapterPacksAreOrdered() {
    GrammarPack articles = serEstar(1);
    articles.folder = "02_articles";
    GrammarPack other = serEstar(1);
    other.chapter = "family";
    const std::vector<GrammarPack> packs = {serEstar(2), other, articles};
    const std::vector<const GrammarPack*> people = chapterPacks(packs, chapter("A1", "people", {"p_1"}));
    CHECK_EQ(people.size(), 2u);
    CHECK_EQ(people.at(0)->folder, std::string("02_articles"));
    CHECK_EQ(people.at(1)->folder, std::string("02_ser_estar"));
    CHECK(chapterPacks(packs, chapter("A2", "people", {"p_2"})).empty());
}

void testUnlockingUsesTheBetterDirectionAndStays() {
    const LevelChapter people = chapter("A1", "people", {"p_1", "p_2"});
    const ProgressMap esDe{{"p_1", 1}, {"p_2", 3}};  // lowest box 1
    const ProgressMap deEs{{"p_1", 2}, {"p_2", 2}};  // lowest box 2
    CHECK_EQ(bestLowestBox(people, esDe, deEs), 2);
    CHECK_EQ(bestLowestBox(people, {}, {}), 0);

    CHECK(!isPackUnlocked(serEstar(1), 0, {}));
    CHECK(isPackUnlocked(serEstar(1), 1, {}));
    CHECK(!isPackUnlocked(serEstar(2), 1, {}));
    CHECK(isPackUnlocked(serEstar(2), 2, {}));
    CHECK(isPackUnlocked(serEstar(2), 0, {{"se_0003", 0}}));   // practised once: stays unlocked
    CHECK(!isPackUnlocked(serEstar(2), 0, {{"se_0001", 3}}));  // examples have no progress of their own
}

void testPracticeIdsAndPercent() {
    const GrammarPack pack = serEstar();
    CHECK(practiceIds(pack) ==
          std::vector<std::string>({"se_0002", "se_0003", "se_0004", "se_0005", "se_0006", "se_0007"}));
    CHECK(packPercent(pack, {}) == 0.0);
    ProgressMap progress;
    for (const std::string& id : practiceIds(pack)) progress[id] = 6;
    CHECK(packPercent(pack, progress) == 100.0);
    progress["se_0002"] = 0;
    progress["se_0003"] = 0;
    progress["se_0004"] = 0;
    CHECK(packPercent(pack, progress) == 50.0);
}

void testRoundTakesLowestBoxesThenOrdersByStage() {
    const GrammarPack pack = serEstar();
    ProgressMap progress{{"se_0002", 5}, {"se_0003", 4}, {"se_0004", 3}, {"se_0005", 0}, {"se_0006", 1}, {"se_0007", 2}};
    for (unsigned seed = 0; seed < 10; ++seed) {
        std::mt19937 random(seed);
        const std::vector<const GrammarExercise*> round = grammarRound(pack, progress, 3, random);
        CHECK_EQ(round.size(), 3u);
        // lowest boxes: se_0005 (0, complete), se_0006 (1, recognize), se_0007 (2, apply)
        CHECK_EQ(round.at(0)->id, std::string("se_0006"));
        CHECK_EQ(round.at(1)->id, std::string("se_0005"));
        CHECK_EQ(round.at(2)->id, std::string("se_0007"));
    }
    std::mt19937 random(1);
    const std::vector<const GrammarExercise*> all = grammarRound(pack, {}, kGrammarRoundSize, random);
    CHECK_EQ(all.size(), 6u);  // examples are never asked
    CHECK(all.front()->stage == GrammarStage::Recognize);
    CHECK(all.back()->stage == GrammarStage::Apply);
}

void testRecognize() {
    const GrammarPack pack = serEstar();
    const GrammarExercise& ex = pack.exercises[3];  // Ana {es} simpática.
    CHECK(isCorrectRecognizeChoice(ex, 0));
    CHECK(!isCorrectRecognizeChoice(ex, 1));
    CHECK(!isCorrectRecognizeChoice(ex, 2));
    const GrammarExercise broken = exercise("x", GrammarStage::Recognize, "{es simpática.", {"es", "está"});
    CHECK(!isCorrectRecognizeChoice(broken, 0));
}

void testCompleteWithSeveralGaps() {
    const GrammarPack pack = serEstar();
    const GrammarExercise& one = pack.exercises[2];  // Tú {eres} mi amigo.
    CHECK(checkComplete(one, {"eres"}, kSpanish).overall == AnswerResult::Correct);
    CHECK(checkComplete(one, {" Eres "}, kSpanish).overall == AnswerResult::Correct);
    CHECK(checkComplete(one, {"es"}, kSpanish).overall == AnswerResult::Wrong);
    CHECK(checkComplete(one, {}, kSpanish).overall == AnswerResult::Wrong);

    const GrammarExercise& two = pack.exercises[4];  // habl{amos} y {somos | estamos}
    const CompleteResult right = checkComplete(two, {"amos", "estamos"}, kSpanish);
    CHECK(right.overall == AnswerResult::Correct);
    CHECK_EQ(right.gaps.size(), 2u);
    const CompleteResult half = checkComplete(two, {"amos", "son"}, kSpanish);
    CHECK(half.overall == AnswerResult::Wrong);
    CHECK(half.gaps.at(0) == AnswerResult::Correct);
    CHECK(half.gaps.at(1) == AnswerResult::Wrong);
    CHECK(checkComplete(two, {"amos"}, kSpanish).overall == AnswerResult::Wrong);  // missing gap

    const GrammarExercise accent = exercise("x", GrammarStage::Complete, "¿Dónde {está} el banco?");
    CHECK(checkComplete(accent, {"esta"}, kSpanish).overall == AnswerResult::AlmostCorrect);
}

void testApplyIgnoresPunctuationAndCase() {
    const GrammarPack pack = serEstar();
    const GrammarExercise& hotel = pack.exercises[1];
    CHECK(checkApply(hotel, "¿Dónde está el hotel?", kSpanish) == AnswerResult::Correct);
    CHECK(checkApply(hotel, "dónde está el hotel", kSpanish) == AnswerResult::Correct);
    CHECK(checkApply(hotel, "  ¿DÓNDE   está el hotel ?", kSpanish) == AnswerResult::Correct);
    CHECK(checkApply(hotel, "donde esta el hotel", kSpanish) == AnswerResult::AlmostCorrect);
    CHECK(checkApply(hotel, "¿Dónde es el hotel?", kSpanish) == AnswerResult::Wrong);
    CHECK(checkApply(hotel, "", kSpanish) == AnswerResult::Wrong);
    CHECK(checkApply(hotel, "¿?", kSpanish) == AnswerResult::Wrong);
    const GrammarExercise& teacher = pack.exercises[6];
    CHECK(checkApply(teacher, "yo soy profesora", kSpanish) == AnswerResult::Correct);
    CHECK(checkApply(teacher, "Soy profesora.", kSpanish) == AnswerResult::Correct);
}

// ---------- storage ----------

const fs::path kChainData = fs::path(VT_FIXTURE_DIR) / "chain" / "data";

void installPack(const fs::path& root) {
    const fs::path dir = root / "data" / "es" / "A1" / "grammar" / "01_articles";
    fs::create_directories(dir);
    std::ofstream(dir / "pack.tsv") << "key\tvalue\ntitle\tArtikel\nchapter\tfamily\norder\t1\nrule\tR.\n"
                                       "mistake\tM.\ncorrection\tC.\n";
    std::ofstream(dir / "exercises.tsv") << "id\tstage\tprompt\tcue\tchoices\tanswer\n"
                                            "articles_0001\trecognize\t{La} madre.\t\tel | la\t\n";
}

void testLevelDataLoadsPacksAndGrammarProgress() {
    test_support::TempDir root;
    fs::copy(kChainData, root.path() / "data", fs::copy_options::recursive);
    installPack(root.path());
    fs::create_directories(root.path() / "progress");
    std::ofstream(root.path() / "progress" / "es_grammar.tsv") << "id\tbox\narticles_0001\t2\n";
    std::ofstream(root.path() / "progress" / "de_es.tsv") << "id\tbox\nfamily_0001\t3\nfamily_0002\t1\n";

    LevelLoad load = loadLevelData(root.path(), "es", "de", Direction::TargetToNative);
    CHECK(load.ok);
    CHECK_EQ(load.data.grammarPacks.size(), 1u);
    CHECK_EQ(load.data.grammarPacks.at(0).title, std::string("Artikel"));
    CHECK_EQ(boxOf(load.data.grammarProgress, "articles_0001"), 2);
    CHECK_EQ(boxOf(load.data.otherProgress, "family_0001"), 3);  // DE -> ES, read for unlocking
    const LevelChapter* family = chapterOfPack(load.data.chain, load.data.grammarPacks.at(0));
    CHECK(family != nullptr);
    CHECK_EQ(bestLowestBox(*family, load.data.progress, load.data.otherProgress), 1);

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
    CHECK_EQ(other.data.grammarPacks.size(), 1u);  // the broken pack is skipped with a warning
    std::size_t warnings = 0;
    for (const std::string& warning : other.warnings) {
        if (warning.find("ignored for grammar unlocking") != std::string::npos) ++warnings;
        if (warning.find("02_broken/pack.tsv: file is missing") != std::string::npos) ++warnings;
    }
    CHECK_EQ(warnings, 2u);

    std::ofstream(root.path() / "progress" / "es_grammar.tsv") << "broken\n";
    CHECK(!loadLevelData(root.path(), "es", "de", Direction::TargetToNative).ok);  // never overwritten
}

void testShippedPacksBelongToChapters() {
    const LevelLoad load = loadLevelData(fs::path(VT_DATA_DIR).parent_path(), "es", "de", Direction::TargetToNative);
    CHECK(!load.data.grammarPacks.empty());
    for (const GrammarPack& pack : load.data.grammarPacks) {
        CHECK(chapterOfPack(load.data.chain, pack) != nullptr);
        CHECK(!practiceIds(pack).empty());
    }
}

} // namespace

int main() {
    testKeyAndChapterOfPack();
    testChapterPacksAreOrdered();
    testUnlockingUsesTheBetterDirectionAndStays();
    testPracticeIdsAndPercent();
    testRoundTakesLowestBoxesThenOrdersByStage();
    testRecognize();
    testCompleteWithSeveralGaps();
    testApplyIgnoresPunctuationAndCase();
    testLevelDataLoadsPacksAndGrammarProgress();
    testBrokenGrammarFilesAndOtherDirection();
    testShippedPacksBelongToChapters();
    return test_support::summary();
}
