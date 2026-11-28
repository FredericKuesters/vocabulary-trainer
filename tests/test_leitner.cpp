// Tests for the Leitner logic in src/Engine/Leitner.*
#include "Engine/Leitner.h"
#include "test_support.h"

#include <algorithm>

namespace {

Vokabel vokabel(const std::string& wort, const std::string& uebersetzung, int fach = 1) {
    Vokabel v;
    v.Fremdwort = wort;
    v.Übersetzung = uebersetzung;
    v.fach = fach;
    return v;
}

void testRichtigeAntwortSteigtEinFach() {
    Vokabel v = vokabel("casa", "Haus", 1);
    wendeAntwortAn(v, true);
    CHECK_EQ(v.fach, 2);
    v.fach = 5;
    wendeAntwortAn(v, true);
    CHECK_EQ(v.fach, 6);
}

void testFach6BleibtBeiRichtigerAntwort() {
    Vokabel v = vokabel("casa", "Haus", kHoechstesFach);
    wendeAntwortAn(v, true);
    CHECK_EQ(v.fach, kHoechstesFach);
}

void testFalscheAntwortSetztAufFach1() {
    Vokabel v = vokabel("casa", "Haus", 4);
    wendeAntwortAn(v, false);
    CHECK_EQ(v.fach, kStartFach);
    wendeAntwortAn(v, false);
    CHECK_EQ(v.fach, kStartFach);
}

void testAntwortVergleichIstExakt() {
    const Vokabel v = vokabel("casa", "Haus");
    CHECK(istRichtigeAntwort(v, "Haus"));
    CHECK(!istRichtigeAntwort(v, "haus"));   // current behaviour: case-sensitive
    CHECK(!istRichtigeAntwort(v, "Haus "));  // current behaviour: no trimming
    CHECK(!istRichtigeAntwort(v, ""));
}

void testIndizesImFach() {
    const std::vector<Vokabel> leer;
    CHECK(indizesImFach(leer, 1).empty());

    const std::vector<Vokabel> liste = {vokabel("a", "A", 1), vokabel("b", "B", 2), vokabel("c", "C", 1)};
    CHECK(indizesImFach(liste, 1) == std::vector<std::size_t>({0, 2}));
    CHECK(indizesImFach(liste, 2) == std::vector<std::size_t>({1}));
    CHECK(indizesImFach(liste, 6).empty());
    CHECK(indizesImFach(liste, 0).empty());
}

void testSucheInFremdwortUndUebersetzung() {
    const std::vector<Vokabel> liste = {vokabel("casa", "Haus"), vokabel("perro", "Hund"), vokabel("casita", "Häuschen")};
    CHECK(sucheVokabeln(liste, "cas") == std::vector<std::size_t>({0, 2}));
    CHECK(sucheVokabeln(liste, "Hund") == std::vector<std::size_t>({1}));
    CHECK(sucheVokabeln(liste, "gato").empty());
    CHECK_EQ(sucheVokabeln(liste, "").size(), 3u);  // empty term matches everything
    CHECK(sucheVokabeln({}, "casa").empty());
}

void testMischenBehaeltAlleVokabeln() {
    std::vector<Vokabel> liste;
    for (int i = 0; i < 20; ++i) liste.push_back(vokabel("w" + std::to_string(i), "t"));
    std::mt19937 zufall(42);
    mischeVokabeln(liste, zufall);

    CHECK_EQ(liste.size(), 20u);
    std::vector<std::string> woerter;
    for (const auto& v : liste) woerter.push_back(v.Fremdwort);
    std::sort(woerter.begin(), woerter.end());
    CHECK(std::adjacent_find(woerter.begin(), woerter.end()) == woerter.end());  // no duplicates, none lost

    std::vector<Vokabel> leer;
    mischeVokabeln(leer, zufall);
    CHECK(leer.empty());
}

} // namespace

int main() {
    testRichtigeAntwortSteigtEinFach();
    testFach6BleibtBeiRichtigerAntwort();
    testFalscheAntwortSetztAufFach1();
    testAntwortVergleichIstExakt();
    testIndizesImFach();
    testSucheInFremdwortUndUebersetzung();
    testMischenBehaeltAlleVokabeln();
    return test_support::summary();
}
