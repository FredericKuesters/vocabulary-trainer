// Tests for src/Engine/Collisions.* (cards whose question looks the same)
#include "Engine/Collisions.h"
#include "test_profiles.h"
#include "test_support.h"

namespace {

const LanguageProfile kGerman = test_profiles::shipped("de");
const LanguageProfile kSpanish = test_profiles::shipped("es");

StudyItem card(const std::string& id, const std::string& question, const std::string& answer,
               const std::string& context = "") {
    StudyItem item;
    item.id = id;
    item.question = question;
    item.questionContext = context;
    item.answer = answer;
    return item;
}

void testSameQuestionUsesQuestionLanguageRules() {
    CHECK(sameQuestion(card("a", "el tiempo", "das Wetter"), card("b", "EL  Tiempo", "die Zeit"), kSpanish));
    CHECK(!sameQuestion(card("a", "el tiempo", "x"), card("b", "tiempo", "y"), kSpanish));        // Spanish article counts
    CHECK(sameQuestion(card("a", "das Haus", "x"), card("b", "Haus", "y"), kGerman));             // German article optional
    CHECK(sameQuestion(card("a", "die Straße", "x"), card("b", "die Strasse", "y"), kGerman));     // spelling ß = ss
    CHECK(!sameQuestion(card("a", "el pez", "x"), card("b", "el pescado", "y"), kSpanish));
}

void testContextSeparatesMeaningPairs() {
    CHECK(!sameQuestion(card("a", "sein", "ser", "dauerhaft"), card("b", "sein", "estar", "vorübergehend"), kGerman));
    CHECK(sameQuestion(card("a", "sein", "ser", "dauerhaft"), card("b", "sein", "ser", "dauerhaft"), kGerman));
}

void testAlternativesOverlap() {
    CHECK(sameQuestion(card("a", "el coche | el carro", "das Auto"), card("b", "el carro", "der Wagen"), kSpanish));
    CHECK(!sameQuestion(card("a", "el coche | el carro", "x"), card("b", "el autobús", "y"), kSpanish));
}

void testAttachCollidingAnswers() {
    const std::vector<StudyItem> pool = {
        card("weather_0001", "el tiempo", "das Wetter"),
        card("time_0001", "el tiempo", "die Zeit"),
        card("time_0002", "la hora", "die Stunde"),
        card("dup_0001", "el tiempo", "die Zeit"),  // same answer only once
    };
    std::vector<StudyItem> asked = {pool[0], pool[2]};
    attachCollidingAnswers(asked, pool, kSpanish);
    CHECK(asked[0].otherAnswers == std::vector<std::string>({"die Zeit"}));
    CHECK(asked[1].otherAnswers.empty());

    std::vector<StudyItem> again = {pool[1]};
    attachCollidingAnswers(again, pool, kSpanish);
    CHECK(again[0].otherAnswers == std::vector<std::string>({"das Wetter"}));  // own answer left out
    attachCollidingAnswers(again, pool, kSpanish);
    CHECK_EQ(again[0].otherAnswers.size(), 1u);  // calling twice does not add twice
}

void testNoCollisionsInEmptyPool() {
    std::vector<StudyItem> asked = {card("a", "el tiempo", "das Wetter")};
    attachCollidingAnswers(asked, {}, kSpanish);
    CHECK(asked[0].otherAnswers.empty());
}

} // namespace

int main() {
    testSameQuestionUsesQuestionLanguageRules();
    testContextSeparatesMeaningPairs();
    testAlternativesOverlap();
    testAttachCollidingAnswers();
    testNoCollisionsInEmptyPool();
    return test_support::summary();
}
