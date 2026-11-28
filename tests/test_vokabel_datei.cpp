// Tests for the legacy file format in src/Storage/VokabelDatei.*
#include "Storage/VokabelDatei.h"
#include "test_support.h"

#include <algorithm>
#include <fstream>

namespace {

void schreibeDatei(const std::filesystem::path& pfad, const std::string& inhalt) {
    std::ofstream datei(pfad);
    datei << inhalt;
}

void testParseFuenfFelder() {
    const Vokabel v = parseVokabelZeile("casa#Haus#feminin#3#La casa es grande.");
    CHECK_EQ(v.Fremdwort, std::string("casa"));
    CHECK_EQ(v.Übersetzung, std::string("Haus"));
    CHECK_EQ(v.Tipp, std::string("feminin"));
    CHECK_EQ(v.fach, 3);
    CHECK_EQ(v.beispielsatz, std::string("La casa es grande."));
}

void testParseVierFelderBekommtPlatzhalterSatz() {
    const Vokabel v = parseVokabelZeile("perro#Hund#Tier#2");
    CHECK_EQ(v.Fremdwort, std::string("perro"));
    CHECK_EQ(v.fach, 2);
    CHECK_EQ(v.beispielsatz, kKeinBeispielsatz);
}

void testParseUngueltigesFachWirdFach1() {
    CHECK_EQ(parseVokabelZeile("a#b#c#x#Satz").fach, 1);
    CHECK_EQ(parseVokabelZeile("a#b#c##Satz").fach, 1);
    CHECK_EQ(parseVokabelZeile("a#b#c#99999999999999#Satz").fach, 1);  // out of range
}

void testParseKaputteZeilenStuerzenNichtAb() {
    const Vokabel ohneRaute = parseVokabelZeile("nurText");
    CHECK(ohneRaute.Fremdwort.empty());
    CHECK_EQ(ohneRaute.fach, 1);

    const Vokabel zweiFelder = parseVokabelZeile("a#b");
    CHECK_EQ(zweiFelder.beispielsatz, std::string("b"));
    CHECK(zweiFelder.Fremdwort.empty());

    const Vokabel leer = parseVokabelZeile("");
    CHECK(leer.Fremdwort.empty());
}

void testRauteImSatzVerschiebtFelder() {
    // Known limitation of the legacy format (fixed by the TSV format in M3).
    const Vokabel v = parseVokabelZeile("casa#Haus#Tipp#2#Satz # mit Raute");
    CHECK_EQ(v.beispielsatz, std::string(" mit Raute"));
    CHECK(v.Fremdwort != "casa");
}

void testFormatUndParseSindUmkehrbar() {
    Vokabel v;
    v.Fremdwort = "árbol";
    v.Übersetzung = "Baum";
    v.Tipp = "männlich";
    v.fach = 6;
    v.beispielsatz = "El árbol es alto.";
    const std::string zeile = formatiereVokabelZeile(v);
    CHECK_EQ(zeile, std::string("árbol#Baum#männlich#6#El árbol es alto."));

    const Vokabel zurueck = parseVokabelZeile(zeile);
    CHECK_EQ(zurueck.Fremdwort, v.Fremdwort);
    CHECK_EQ(zurueck.Übersetzung, v.Übersetzung);
    CHECK_EQ(zurueck.Tipp, v.Tipp);
    CHECK_EQ(zurueck.fach, v.fach);
    CHECK_EQ(zurueck.beispielsatz, v.beispielsatz);
}

void testSpeichernUndLaden() {
    test_support::TempDir ordner;
    const std::string datei = (ordner.path() / "Spanisch.txt").string();

    Vokabel a;
    a.Fremdwort = "casa"; a.Übersetzung = "Haus"; a.Tipp = "t"; a.fach = 2; a.beispielsatz = "s";
    Vokabel b = a;
    b.Fremdwort = "perro"; b.fach = 5;
    CHECK(speichereVokabelDatei({a, b}, datei));

    std::vector<Vokabel> geladen;
    CHECK(ladeVokabelDatei(datei, geladen));
    CHECK_EQ(geladen.size(), 2u);
    CHECK_EQ(geladen[1].Fremdwort, std::string("perro"));
    CHECK_EQ(geladen[1].fach, 5);

    CHECK(speichereVokabelDatei({}, datei));  // empty list -> empty file
    CHECK(ladeVokabelDatei(datei, geladen));
    CHECK(geladen.empty());
}

void testLadenUeberspringtLeereZeilenUndErsetztListe() {
    test_support::TempDir ordner;
    const auto datei = ordner.path() / "Spanisch.txt";
    schreibeDatei(datei, "\ncasa#Haus#t#1#s\n\nperro#Hund#t#2\n\n");

    std::vector<Vokabel> liste(3);  // old content must be replaced
    CHECK(ladeVokabelDatei(datei.string(), liste));
    CHECK_EQ(liste.size(), 2u);
    CHECK_EQ(liste[1].beispielsatz, kKeinBeispielsatz);
}

void testLadenFehlendeDateiLaesstListeUnveraendert() {
    test_support::TempDir ordner;
    std::vector<Vokabel> liste(2);
    CHECK(!ladeVokabelDatei((ordner.path() / "gibtsnicht.txt").string(), liste));
    CHECK_EQ(liste.size(), 2u);
}

void testFindeSprachDateien() {
    test_support::TempDir ordner;
    schreibeDatei(ordner.path() / "Spanisch.txt", "");
    schreibeDatei(ordner.path() / "Englisch.txt", "");
    schreibeDatei(ordner.path() / "CMakeCache.txt", "");
    schreibeDatei(ordner.path() / "notizen.md", "");
    std::filesystem::create_directory(ordner.path() / "ordner.txt");

    std::vector<std::string> dateien = findeSprachDateien(ordner.path());
    std::sort(dateien.begin(), dateien.end());
    CHECK(dateien == std::vector<std::string>({"Englisch.txt", "Spanisch.txt"}));

    test_support::TempDir leer;
    CHECK(findeSprachDateien(leer.path()).empty());
}

void testErstelleLeereSprachDatei() {
    test_support::TempDir ordner;
    const auto datei = ordner.path() / "Polnisch.txt";
    CHECK(erstelleLeereSprachDatei(datei.string()));
    CHECK(std::filesystem::exists(datei));
    CHECK_EQ(std::filesystem::file_size(datei), 0u);
    CHECK(!erstelleLeereSprachDatei((ordner.path() / "fehlt" / "x.txt").string()));
}

} // namespace

int main() {
    testParseFuenfFelder();
    testParseVierFelderBekommtPlatzhalterSatz();
    testParseUngueltigesFachWirdFach1();
    testParseKaputteZeilenStuerzenNichtAb();
    testRauteImSatzVerschiebtFelder();
    testFormatUndParseSindUmkehrbar();
    testSpeichernUndLaden();
    testLadenUeberspringtLeereZeilenUndErsetztListe();
    testLadenFehlendeDateiLaesstListeUnveraendert();
    testFindeSprachDateien();
    testErstelleLeereSprachDatei();
    return test_support::summary();
}
