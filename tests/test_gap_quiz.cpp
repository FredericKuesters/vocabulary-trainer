// Tests for src/Engine/GapQuiz.* (gap text exercises of Level Mode)
#include "Engine/GapQuiz.h"
#include "Storage/LevelChainLoader.h"
#include "test_profiles.h"
#include "test_support.h"

#include <algorithm>
#include <set>

namespace {

const LanguageProfile kSpanish = test_profiles::shipped("es");

Term target(const std::string& id, const std::string& word, const std::string& sentence,
            std::vector<std::string> extra = {}) {
    Term term{id, word, "Hinweis", sentence, ""};
    term.extraGapSentences = std::move(extra);
    return term;
}

Term native(const std::string& id, const std::string& word, const std::string& context = "") {
    return Term{id, word, "Hinweis", "Satz.", context};
}

GapText parsed(const std::string& sentence) {
    return parseGapText(sentence).text;
}

// Verbs and nouns of one chapter, like a real chapter file.
LevelChapter verbsAndNouns() {
    LevelChapter chapter{"A1", "mixed", {}, {}};
    const std::vector<std::pair<Term, Term>> pairs = {
        {target("m_0001", "ser", "{Soy} profesora."), native("m_0001", "sein", "dauerhaft")},
        {target("m_0002", "estar", "Hoy {estoy} cansado."), native("m_0002", "sein", "vorübergehend")},
        {target("m_0003", "tener", "{Tengo} una bicicleta."), native("m_0003", "haben")},
        {target("m_0004", "querer", "{Queremos} ir al cine."), native("m_0004", "wollen")},
        {target("m_0005", "ir | andar", "Ahora me {voy} a casa."), native("m_0005", "gehen")},
        {target("m_0006", "la casa", "La {casa} es grande."), native("m_0006", "das Haus | das Heim")},
        {target("m_0007", "el perro", "El {perro} duerme."), native("m_0007", "der Hund")},
        {target("m_0008", "la mesa", "La {mesa} es nueva."), native("m_0008", "der Tisch")},
    };
    for (const auto& [t, n] : pairs) {
        chapter.targetTerms.push_back(t);
        chapter.nativeTerms.push_back(n);
    }
    return chapter;
}

void testModeFollowsTheBox() {
    CHECK(gapModeForBox(0) == GapMode::Choice);
    CHECK(gapModeForBox(1) == GapMode::Choice);
    CHECK(gapModeForBox(2) == GapMode::Typing);
    CHECK(gapModeForBox(6) == GapMode::Typing);
}

void testProgressKeyAndPool() {
    CHECK_EQ(gapProgressKey("es"), std::string("es_gap"));
    const Term term = target("t_0001", "traer", "{Tráeme} agua.", {"¿Me {traes} agua?", "Te {traigo} agua."});
    CHECK(gapSentencePool(term) ==
          std::vector<std::string>({"{Tráeme} agua.", "¿Me {traes} agua?", "Te {traigo} agua."}));
    CHECK(gapSentencePool(target("t_0002", "x", "{X}.")).size() == 1u);
}

void testNewWordIsAChoiceWithFourDifferentOptions() {
    const LevelChapter chapter = verbsAndNouns();
    std::mt19937 random(1);
    const std::optional<GapItem> item = makeGapItem(chapter, 0, {}, kSpanish, random);
    CHECK(item.has_value());
    CHECK(item->mode == GapMode::Choice);
    CHECK_EQ(item->id, std::string("m_0001"));
    CHECK_EQ(blankedText(item->sentence), std::string("___ profesora."));
    CHECK_EQ(item->cue, std::string("sein"));
    CHECK_EQ(item->cueContext, std::string("dauerhaft"));
    CHECK_EQ(item->choices.size(), kChoiceCount);
    CHECK(std::count(item->choices.begin(), item->choices.end(), std::string("Soy")) == 1);
    CHECK_EQ(std::set<std::string>(item->choices.begin(), item->choices.end()).size(), kChoiceCount);
}

void testDistractorsPreferTheSameKindOfWordAndItsCase() {
    const LevelChapter chapter = verbsAndNouns();
    for (unsigned seed = 0; seed < 20; ++seed) {
        std::mt19937 random(seed);
        // Asked: a verb at the start of the sentence -> other verbs, written with a capital letter.
        const std::vector<std::string> verbs = gapDistractors(chapter, 0, parsed("{Soy} profesora."), {"Soy"}, kSpanish, random);
        CHECK_EQ(verbs.size(), kChoiceCount - 1);
        for (const std::string& word : verbs) {
            CHECK(word == "Estoy" || word == "Tengo" || word == "Queremos" || word == "Voy");
        }
        // Asked: a noun -> other nouns, in lower case.
        const std::vector<std::string> nouns = gapDistractors(chapter, 6, parsed("El {perro} duerme."), {"perro"}, kSpanish, random);
        CHECK(std::find(nouns.begin(), nouns.end(), "casa") != nouns.end());
        CHECK(std::find(nouns.begin(), nouns.end(), "mesa") != nouns.end());
    }
}

void testDistractorsPreferTheSameFormOfWord() {
    LevelChapter chapter = verbsAndNouns();
    chapter.targetTerms[3].exampleSentence = "Voy a {querer} más.";  // infinitive, like its word list form
    for (unsigned seed = 0; seed < 20; ++seed) {
        std::mt19937 random(seed);
        const std::vector<std::string> words = gapDistractors(chapter, 0, parsed("{Soy} profesora."), {"Soy"}, kSpanish, random);
        CHECK(std::find(words.begin(), words.end(), "Querer") == words.end());  // inflected verbs come first
    }
}

// Nouns of both genders, singular and plural.
LevelChapter drinksAndClothes() {
    LevelChapter chapter{"A1", "nouns", {}, {}};
    const std::vector<std::pair<std::string, std::string>> words = {
        {"la cerveza", "Una {cerveza}, por favor."}, {"la sopa", "La {sopa} está caliente."},
        {"la mesa", "La {mesa} es nueva."},          {"la taza", "Mi {taza} es azul."},
        {"el vino", "El {vino} es tinto."},          {"el zumo", "Me gusta el {zumo}."},
        {"el zapato", "Los {zapatos} son nuevos."},  {"el calcetín", "Los {calcetines} son blancos."},
        {"la bota", "Me pongo las {botas}."},        {"el vaso", "Un {vaso} de agua."},
    };
    for (std::size_t i = 0; i < words.size(); ++i) {
        const std::string id = "n_000" + std::to_string(i);
        chapter.targetTerms.push_back(target(id, words[i].first, words[i].second));
        chapter.nativeTerms.push_back(native(id, "Wort" + std::to_string(i)));
    }
    return chapter;
}

void testArticleBeforeTheGapKeepsGenderAndNumber() {
    const LevelChapter chapter = drinksAndClothes();
    for (unsigned seed = 0; seed < 20; ++seed) {
        std::mt19937 random(seed);
        // "Una ___": feminine singular words only (sopa, mesa, taza).
        const std::vector<std::string> feminine =
            gapDistractors(chapter, 0, parsed("Una {cerveza}, por favor."), {"cerveza"}, kSpanish, random);
        CHECK(std::set<std::string>(feminine.begin(), feminine.end()) ==
              std::set<std::string>({"sopa", "mesa", "taza"}));
        // "Los ___" (plural of el zapato): the masculine plural first, then other plurals.
        const std::vector<std::string> plural =
            gapDistractors(chapter, 6, parsed("Los {zapatos} son nuevos."), {"zapatos"}, kSpanish, random);
        CHECK_EQ(plural.at(0), std::string("calcetines"));
        CHECK_EQ(plural.at(1), std::string("botas"));
        // Article after "¿" and in capitals still counts.
        const std::vector<std::string> asked =
            gapDistractors(chapter, 0, parsed("¿UNA {cerveza}?"), {"cerveza"}, kSpanish, random);
        CHECK(std::set<std::string>(asked.begin(), asked.end()) == std::set<std::string>({"sopa", "mesa", "taza"}));
    }
}

void testWithoutArticleBeforeTheGapGenderDoesNotCount() {
    const LevelChapter chapter = drinksAndClothes();
    std::set<std::string> seen;
    for (unsigned seed = 0; seed < 40; ++seed) {
        std::mt19937 random(seed);
        const std::vector<std::string> words =
            gapDistractors(chapter, 3, parsed("Mi {taza} es azul."), {"taza"}, kSpanish, random);
        seen.insert(words.begin(), words.end());
    }
    CHECK(seen.count("vino") == 1);  // "Mi ___" shows no gender, so masculine words appear too
}

void testDistractorsNeverRepeatAnAcceptedAnswer() {
    LevelChapter chapter = verbsAndNouns();
    chapter.targetTerms[2].exampleSentence = "{Estoy} aquí.";  // same form as an accepted answer
    std::mt19937 random(3);
    const std::vector<std::string> words = gapDistractors(chapter, 0, parsed("{Soy} profesora."), {"Soy", "Estoy"}, kSpanish, random);
    CHECK(std::find(words.begin(), words.end(), "Estoy") == words.end());
    CHECK_EQ(std::set<std::string>(words.begin(), words.end()).size(), words.size());
}

void testHigherBoxIsTyping() {
    const LevelChapter chapter = verbsAndNouns();
    std::mt19937 random(1);
    const ProgressMap progress{{"m_0001", 2}};
    const std::optional<GapItem> item = makeGapItem(chapter, 0, progress, kSpanish, random);
    CHECK(item->mode == GapMode::Typing);
    CHECK(item->choices.empty());
}

void testTooFewOptionsBecomeTyping() {
    LevelChapter single{"A1", "one", {target("o_0001", "ser", "{Soy} yo.")}, {native("o_0001", "sein")}};
    std::mt19937 random(1);
    CHECK(makeGapItem(single, 0, {}, kSpanish, random)->mode == GapMode::Typing);
}

void testSentenceIsPickedFromThePool() {
    LevelChapter chapter{"A1", "pool", {target("p_0001", "traer", "{Tráeme} agua.", {"¿Me {traes} agua?"})},
                         {native("p_0001", "bringen")}};
    std::set<std::string> seen;
    for (unsigned seed = 0; seed < 40; ++seed) {
        std::mt19937 random(seed);
        seen.insert(blankedText(makeGapItem(chapter, 0, {}, kSpanish, random)->sentence));
    }
    CHECK(seen == std::set<std::string>({"___ agua.", "¿Me ___ agua?"}));
}

void testBrokenSentencesAreSkipped() {
    LevelChapter chapter{"A1", "broken", {target("b_0001", "ser", "{Soy profesora.", {"{Soy} yo."}),
                                          target("b_0002", "estar", "Estoy {aquí} {hoy}.")},
                         {native("b_0001", "sein"), native("b_0002", "sein")}};
    std::mt19937 random(1);
    CHECK_EQ(blankedText(makeGapItem(chapter, 0, {}, kSpanish, random)->sentence), std::string("___ yo."));
    CHECK(!makeGapItem(chapter, 1, {}, kSpanish, random).has_value());
}

void testTypedAnswersAndChoices() {
    const LevelChapter chapter = verbsAndNouns();
    std::mt19937 random(5);
    GapItem item = *makeGapItem(chapter, 0, {}, kSpanish, random);
    CHECK(checkGapAnswer(item, "soy", kSpanish) == AnswerResult::Correct);
    CHECK(checkGapAnswer(item, "  Soy ", kSpanish) == AnswerResult::Correct);
    CHECK(checkGapAnswer(item, "estoy", kSpanish) == AnswerResult::Wrong);
    CHECK(checkGapAnswer(item, "", kSpanish) == AnswerResult::Wrong);

    const std::size_t correct = static_cast<std::size_t>(
        std::find(item.choices.begin(), item.choices.end(), std::string("Soy")) - item.choices.begin());
    CHECK(isCorrectGapChoice(item, correct));
    for (std::size_t i = 0; i < item.choices.size(); ++i) {
        if (i != correct) CHECK(!isCorrectGapChoice(item, i));
    }
    CHECK(!isCorrectGapChoice(item, item.choices.size()));

    item.answers = {"Tráeme", "Mándame"};
    CHECK(checkGapAnswer(item, "mándame", kSpanish) == AnswerResult::Correct);
    CHECK(checkGapAnswer(item, "traeme", kSpanish) == AnswerResult::AlmostCorrect);  // counts as wrong
}

void testRoundTakesLowestBoxesFirst() {
    const LevelChapter chapter = verbsAndNouns();
    ProgressMap progress;
    for (const std::string& id : chapter.ids()) progress[id] = 3;
    progress["m_0004"] = 0;
    progress["m_0007"] = 1;
    std::mt19937 random(2);
    const std::vector<GapItem> round = gapRoundItems(chapter, progress, 3, kSpanish, random);
    CHECK_EQ(round.size(), 3u);
    CHECK_EQ(round.at(0).id, std::string("m_0004"));
    CHECK_EQ(round.at(1).id, std::string("m_0007"));
    CHECK(round.at(0).mode == GapMode::Choice);
    CHECK(round.at(2).mode == GapMode::Typing);
    CHECK_EQ(gapRoundItems(chapter, progress, 50, kSpanish, random).size(), chapter.targetTerms.size());
}

// Every word of the shipped Spanish chain gets a gap item, and new words get four choices.
void testShippedChainGivesAnItemForEveryWord() {
    const LevelChainLoad load = loadLevelChain(VT_DATA_DIR, "es", "de");
    CHECK(load.errors.empty());
    std::mt19937 random(7);
    std::size_t words = 0;
    std::size_t withExtras = 0;
    for (const LevelChapter& chapter : load.chain) {
        for (std::size_t i = 0; i < chapter.targetTerms.size(); ++i) {
            const std::optional<GapItem> item = makeGapItem(chapter, i, {}, kSpanish, random);
            CHECK(item.has_value());
            if (!item) continue;
            CHECK_EQ(item->choices.size(), kChoiceCount);
            ++words;
            withExtras += chapter.targetTerms[i].extraGapSentences.empty() ? 0 : 1;
        }
    }
    CHECK_EQ(words, 1329u);
    CHECK_EQ(withExtras, 7u);
}

} // namespace

int main() {
    testModeFollowsTheBox();
    testProgressKeyAndPool();
    testNewWordIsAChoiceWithFourDifferentOptions();
    testDistractorsPreferTheSameKindOfWordAndItsCase();
    testDistractorsPreferTheSameFormOfWord();
    testArticleBeforeTheGapKeepsGenderAndNumber();
    testWithoutArticleBeforeTheGapGenderDoesNotCount();
    testDistractorsNeverRepeatAnAcceptedAnswer();
    testHigherBoxIsTyping();
    testTooFewOptionsBecomeTyping();
    testSentenceIsPickedFromThePool();
    testBrokenSentencesAreSkipped();
    testTypedAnswersAndChoices();
    testRoundTakesLowestBoxesFirst();
    testShippedChainGivesAnItemForEveryWord();
    return test_support::summary();
}
