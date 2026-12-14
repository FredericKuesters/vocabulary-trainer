"""Tests for tools/validate_data.py (run: python3 -m unittest discover -s tools/tests)."""

from __future__ import annotations

import io
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import validate_data  # noqa: E402

HEADER = "id\tword\tcontext\thint\texample_sentence\n"
DE_PROFILE = ("key\tvalue\nname\tGerman\narticle\tder\narticle\tdie\narticle\tdas\narticle\tein\n"
              "answer_article\toptional\nspelling\tä=ae\nspelling\tß=ss\n")
ES_PROFILE = "key\tvalue\nname\tSpanish\narticle\tel\narticle\tla\nanswer_article\trequired\naccent\tá=a\n"


class DataFolder:
    """A temporary data/ folder that tests fill with files."""

    def __init__(self) -> None:
        self._dir = tempfile.TemporaryDirectory()
        self.root = Path(self._dir.name) / "data"
        self.write("de/language.tsv", DE_PROFILE)
        self.write("es/language.tsv", ES_PROFILE)

    def write(self, relative: str, content: str) -> Path:
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")
        return path

    def chapter(self, lang: str, name: str, *rows: str, level: str = "A1") -> None:
        self.write(f"{lang}/{level}/{name}", HEADER + "".join(row + "\n" for row in rows))

    def validate(self) -> validate_data.Report:
        report, _ = validate_data.validate(self.root, "de")
        return report

    def close(self) -> None:
        self._dir.cleanup()


class ValidatorTestCase(unittest.TestCase):
    def setUp(self) -> None:
        self.data = DataFolder()
        self.addCleanup(self.data.close)

    def assertClean(self, report: validate_data.Report) -> None:
        self.assertEqual(report.errors, [])

    def assertError(self, report: validate_data.Report, fragment: str) -> None:
        self.assertTrue(any(fragment in e for e in report.errors), f"no error with '{fragment}' in {report.errors}")


class ValidDataTests(ValidatorTestCase):
    def test_valid_master_and_translation(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tMeine Mutter kocht.")
        self.data.chapter("es", "01_family.tsv", "family_0001\tla madre\t\tfeminin\tMi {madre} cocina.")
        report = self.data.validate()
        self.assertClean(report)
        self.assertEqual(report.warnings, [])

    def test_untranslated_master_ids_are_a_warning(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.",
                          "family_0002\tder Vater\t\tmännliches Elternteil\tSatz.")
        self.data.chapter("es", "01_family.tsv", "family_0001\tla madre\t\tfeminin\t{Frase}.")
        report = self.data.validate()
        self.assertClean(report)
        self.assertTrue(any("1 master ids not translated" in w for w in report.warnings))

    def test_real_data_folder_is_valid(self) -> None:
        real = Path(__file__).resolve().parents[2] / "data"
        report, _ = validate_data.validate(real, "de")
        self.assertEqual(report.errors, [])


class FileStructureTests(ValidatorTestCase):
    def test_missing_native_folder(self) -> None:
        with tempfile.TemporaryDirectory() as empty:
            report, _ = validate_data.validate(Path(empty), "de")
        self.assertError(report, "native language folder 'de' is missing")

    def test_bad_header_and_field_count(self) -> None:
        self.data.write("de/A1/01_family.tsv", "id\tword\n")
        self.data.write("de/A1/02_food.tsv", HEADER + "food_0001\tdas Brot\tGebäck\n")
        report = self.data.validate()
        self.assertError(report, "01_family.tsv:1: header must be")
        self.assertError(report, "02_food.tsv:2: expected 5 fields, found 3")

    def test_empty_fields_and_spaces(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\t\t\tSatz.",
                          "family_0002\t der Vater\t\tmännliches Elternteil\tSatz.")
        report = self.data.validate()
        self.assertError(report, "'hint' is empty")
        self.assertError(report, "'word' has spaces at the start or end")

    def test_empty_files_are_errors(self) -> None:
        self.data.write("de/A1/01_family.tsv", "")
        self.data.write("de/A1/02_food.tsv", HEADER)
        report = self.data.validate()
        self.assertError(report, "01_family.tsv: file is empty")
        self.assertError(report, "02_food.tsv: chapter has no words")

    def test_file_and_folder_names(self) -> None:
        self.data.chapter("de", "1_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.")
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.",
                          level="Z9")
        self.data.write("de/A1/notes.txt", "x")
        report = self.data.validate()
        self.assertError(report, "file name must look like 01_topic.tsv")
        self.assertError(report, "unknown level folder")
        self.assertTrue(any("notes.txt: ignored" in w for w in report.warnings))


class IdTests(ValidatorTestCase):
    def test_id_pattern_and_topic(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_1\tdie Mutter\t\tweibliches Elternteil\tSatz.",
                          "food_0001\tder Vater\t\tmännliches Elternteil\tSatz.")
        report = self.data.validate()
        self.assertError(report, "id 'family_1' must look like family_0001")
        self.assertError(report, "must start with the file topic 'family_'")

    def test_duplicate_ids(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.",
                          "family_0001\tder Vater\t\tmännliches Elternteil\tSatz.")
        self.assertError(self.data.validate(), "duplicate id family_0001")

    def test_numbers_continue_per_topic_across_levels(self) -> None:
        self.data.chapter("de", "05_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.")
        self.data.chapter("de", "05_family.tsv", "family_0002\tdie Nichte\t\tTochter von Bruder oder Schwester\tSatz.",
                          level="A2")
        self.assertClean(self.data.validate())

    def test_number_below_lower_level_is_an_error(self) -> None:
        self.data.chapter("de", "05_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.",
                          "family_0003\tder Vater\t\tmännliches Elternteil\tSatz.")
        self.data.chapter("de", "05_family.tsv", "family_0002\tdie Nichte\t\tTochter von Bruder oder Schwester\tSatz.",
                          level="A2")
        self.assertError(self.data.validate(),
                         "id family_0002 must be higher than family_0003 in A1 (numbers continue per topic")

    def test_numbering_is_checked_against_every_lower_level(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.")
        self.data.chapter("de", "01_family.tsv", "family_0005\tdie Nichte\t\tTochter von Bruder oder Schwester\tSatz.",
                          level="A2")
        self.data.chapter("de", "01_family.tsv", "family_0004\tdie Schwiegermutter\t\tMutter des Ehepartners\tSatz.",
                          level="B1")
        self.assertError(self.data.validate(), "id family_0004 must be higher than family_0005 in A2")

    def test_numbering_ignores_other_topics_and_gaps(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0009\tdie Mutter\t\tweibliches Elternteil\tSatz.")
        self.data.chapter("de", "01_food.tsv", "food_0001\tdas Brot\t\tGebäck aus Mehl\tSatz.", level="A2")
        self.data.chapter("de", "02_family.tsv", "family_0020\tdie Nichte\t\tTochter von Bruder oder Schwester\tSatz.",
                          level="A2")
        self.assertClean(self.data.validate())

    def test_numbering_order_inside_a_level_is_free(self) -> None:
        # e.g. a meaning pair added later to A1 (basic_verbs_0026 next to basic_verbs_0021)
        self.data.chapter("de", "01_family.tsv", "family_0002\tdie Mutter\t\tweibliches Elternteil\tSatz.",
                          "family_0001\tder Vater\t\tmännliches Elternteil\tSatz.")
        self.assertClean(self.data.validate())

    def test_numbering_is_only_checked_in_the_master(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.",
                          "family_0003\tder Vater\t\tmännliches Elternteil\tSatz.")
        self.data.chapter("de", "01_family.tsv", "family_0002\tdie Nichte\t\tTochter von Bruder oder Schwester\tSatz.",
                          level="A2")
        self.data.chapter("es", "01_family.tsv", "family_0002\tla sobrina\t\tfeminin\t{Frase}.", level="A2")
        report = self.data.validate()
        self.assertEqual(sum("numbers continue" in e for e in report.errors), 1)
        self.assertTrue(all(e.startswith("de/") for e in report.errors if "numbers continue" in e))

    def test_ids_are_unique_across_levels(self) -> None:
        self.data.chapter("de", "05_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.")
        self.data.chapter("de", "05_family.tsv", "family_0001\tdie Nichte\t\tTochter von Bruder oder Schwester\tSatz.",
                          level="A2")
        self.assertError(self.data.validate(), "duplicate id family_0001")

    def test_topic_only_once_per_level(self) -> None:
        self.data.chapter("de", "03_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.")
        self.data.chapter("de", "07_family.tsv", "family_0002\tder Vater\t\tmännliches Elternteil\tSatz.")
        self.assertError(self.data.validate(), "topic 'family' already used by 03_family.tsv in A1")

    def test_translation_ids_must_match_master(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.")
        self.data.chapter("de", "02_food.tsv", "food_0001\tdas Brot\t\tGebäck aus Mehl\tSatz.")
        self.data.chapter("es", "01_family.tsv", "family_0009\tla tía\t\tfeminin\t{Frase}.")
        self.data.chapter("es", "02_food.tsv", "food_0001\tel pan\t\tmaskulin\t{Frase}.", level="A2")
        report = self.data.validate()
        self.assertError(report, "id family_0009 does not exist in the master list")
        self.assertError(report, "id food_0001 belongs to de/A1/02_food.tsv")


class DuplicateWordTests(ValidatorTestCase):
    def test_same_word_without_context_is_an_error(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\t\tElternteil\tSatz.")
        self.data.chapter("de", "02_people.tsv", "people_0001\tMutter\t\tweiblicher Elternteil\tSatz.")
        self.assertError(self.data.validate(), "a meaning pair needs a context")

    def test_same_alternative_twice_in_one_entry(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mama | die Mama\t\tElternteil\tSatz.")
        self.assertError(self.data.validate(), "appears twice in family_0001")

    def test_meaning_pair_with_contexts_is_a_note(self) -> None:
        self.data.chapter("de", "03_basic_verbs.tsv",
                          "basic_verbs_0001\tsein\tdauerhaft\tEigenschaft, Herkunft\tIch bin Lehrer.",
                          "basic_verbs_0002\tsein\tvorübergehend\tZustand, Ort\tIch bin müde.")
        report = self.data.validate()
        self.assertClean(report)
        self.assertTrue(any("meaning pair 'sein': basic_verbs_0001 (dauerhaft) / basic_verbs_0002 (vorübergehend)" in n
                            for n in report.notes))

    def test_meaning_pair_needs_different_contexts(self) -> None:
        self.data.chapter("de", "03_basic_verbs.tsv",
                          "basic_verbs_0001\tsein\tZustand\tEigenschaft\tIch bin Lehrer.",
                          "basic_verbs_0002\tsein\tZustand\tOrt\tIch bin müde.")
        self.assertError(self.data.validate(), "needs different contexts")

    def test_context_only_for_meaning_pairs(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\tweiblich\tElternteil\tSatz.")
        self.assertError(self.data.validate(), "only allowed for meaning pairs")

    def test_context_format(self) -> None:
        self.data.chapter("de", "03_basic_verbs.tsv",
                          "basic_verbs_0001\tsein\t(dauerhaft)\tEigenschaft\tIch bin Lehrer.",
                          "basic_verbs_0002\tsein\tvorübergehend, also nur für eine Weile\tOrt\tIch bin müde.")
        report = self.data.validate()
        self.assertError(report, "must not contain brackets")
        self.assertError(report, "longer than 30 characters")

    def test_spelling_variants_count_as_duplicates(self) -> None:
        self.data.chapter("de", "01_people.tsv", "people_0001\tdas Mädchen\t\tjunges weibliches Kind\tSatz.",
                          "people_0002\tdas Maedchen\t\tjunges weibliches Kind\tSatz.")
        self.assertError(self.data.validate(), "'das Mädchen' also exists as people_0001")

    def test_target_collision_is_a_note(self) -> None:
        self.data.chapter("de", "01_weather.tsv", "weather_0001\tdas Wetter\t\tSonne oder Regen\tSatz.",
                          "weather_0002\tdie Zeit\t\tläuft immer weiter\tSatz.")
        self.data.chapter("es", "01_weather.tsv", "weather_0001\tel tiempo\t\tmaskulin\t{Frase}.",
                          "weather_0002\tel tiempo\t\tmaskulin\t{Frase}.")
        report = self.data.validate()
        self.assertClean(report)
        self.assertTrue(any("collision 'el tiempo': weather_0001, weather_0002" in n for n in report.notes))

    def test_required_article_keeps_words_apart(self) -> None:
        # Spanish requires the article: "la tarde" and "tarde" are different questions, no collision.
        self.data.chapter("de", "01_time.tsv", "time_0001\tder Nachmittag\t\tZeit nach dem Mittag\tSatz.",
                          "time_0002\tspät\t\tnach der richtigen Zeit\tSatz.")
        self.data.chapter("es", "01_time.tsv", "time_0001\tla tarde\t\tfeminin\t{Frase}.",
                          "time_0002\ttarde\t\tAdverb\t{Frase}.")
        report = self.data.validate()
        self.assertClean(report)
        self.assertFalse(any("collision" in n for n in report.notes), report.notes)

    def test_target_language_has_no_context(self) -> None:
        self.data.chapter("de", "01_weather.tsv", "weather_0001\tdas Wetter\t\tSonne oder Regen\tSatz.")
        self.data.chapter("es", "01_weather.tsv", "weather_0001\tel tiempo\tclima\tmaskulin\t{Frase}.")
        self.assertError(self.data.validate(), "context is only used in the native language")

    def test_context_must_not_reveal_target_answer(self) -> None:
        self.data.chapter("de", "03_basic_verbs.tsv",
                          "basic_verbs_0001\tsein\twie ser\tEigenschaft\tIch bin Lehrer.",
                          "basic_verbs_0002\tsein\tvorübergehend\tOrt\tIch bin müde.")
        self.data.chapter("es", "03_basic_verbs.tsv",
                          "basic_verbs_0001\tser\t\tunregelmäßig\t{Soy} profesor.",
                          "basic_verbs_0002\testar\t\tunregelmäßig\t{Estoy} cansado.")
        self.assertError(self.data.validate(), "context 'wie ser' reveals the es answer 'ser'")


class HintTests(ValidatorTestCase):
    def check_hint(self, word: str, hint: str) -> validate_data.Report:
        self.data.chapter("de", "01_test.tsv", f"test_0001\t{word}\t\t{hint}\tSatz.")
        return self.data.validate()

    def test_hint_with_answer_word(self) -> None:
        self.assertError(self.check_hint("die Mutter", "Mutter des Vaters"), "reveals the answer 'die Mutter'")

    def test_hint_with_compound_of_answer(self) -> None:
        self.assertError(self.check_hint("die Mutter", "wie eine Großmutter"), "reveals the answer")

    def test_hint_with_inflected_form(self) -> None:
        self.assertError(self.check_hint("der Hund", "mehrere Hunde bellen"), "reveals the answer")

    def test_hint_with_spelling_variant(self) -> None:
        self.assertError(self.check_hint("das Mädchen", "ein Maedchen eben"), "reveals the answer")

    def test_short_word_only_matches_word_start(self) -> None:
        self.assertClean(self.check_hint("das Ei", "kleines, ovales Lebensmittel"))
        self.assertError(self._fresh("das Ei", "Eier legt das Huhn").validate(), "reveals the answer")

    def test_article_and_grammar_notes_are_allowed(self) -> None:
        self.assertClean(self.check_hint("der Montag", "der erste Tag der Woche, maskulin"))

    def test_every_alternative_is_checked(self) -> None:
        self.assertError(self.check_hint("das Auto | der Wagen", "Wagen mit Motor"), "reveals the answer 'der Wagen'")

    def test_multi_word_answers(self) -> None:
        self.assertError(self.check_hint("Guten Morgen", "Gruß am Morgen"), "reveals the answer")
        self.assertClean(self._fresh("Guten Morgen", "Gruß am frühen Tag").validate())

    def test_single_letters_are_ignored(self) -> None:
        self.assertClean(self.check_hint("die U-Bahn", "fährt unter der Erde"))
        self.assertError(self._fresh("die U-Bahn", "Bahn unter der Erde").validate(), "reveals the answer")

    def test_spanish_hint_uses_spanish_articles(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.")
        self.data.chapter("es", "01_family.tsv", "family_0001\tla madre\t\tfeminin, Mehrzahl: las madres\t{Frase}.")
        self.assertError(self.data.validate(), "es/A1/01_family.tsv:2: hint 'feminin, Mehrzahl: las madres'")

    def _fresh(self, word: str, hint: str) -> DataFolder:
        folder = DataFolder()
        self.addCleanup(folder.close)
        folder.chapter("de", "01_test.tsv", f"test_0001\t{word}\t\t{hint}\tSatz.")
        return folder


class ProfileTests(ValidatorTestCase):
    def test_invalid_profiles(self) -> None:
        cases = {
            "key\tvalue\nanswer_article\trequired\n": "'name' must appear exactly once",
            "key\tvalue\nname\tX\n": "'answer_article' must appear exactly once",
            "key\tvalue\nname\tX\nanswer_article\tmaybe\n": "answer_article must be required or optional",
            "key\tvalue\nname\tX\nanswer_article\trequired\ncolour\tred\n": "unknown key 'colour'",
            "key\tvalue\nname\tX\nanswer_article\trequired\naccent\tá=ab\n": "accent must look like x=y",
            "key\tvalue\nname\tX\nanswer_article\trequired\narticle\tthe one\n": "article must be one word",
        }
        for body, fragment in cases.items():
            with self.subTest(fragment=fragment):
                self.data.write("es/language.tsv", body)
                self.assertError(self.data.validate(), fragment)

    def test_missing_profile(self) -> None:
        (self.data.root / "es" / "language.tsv").unlink()
        self.assertError(self.data.validate(), "language profile is missing")


class GapTests(ValidatorTestCase):
    def master(self, example: str = "Ich bin Lehrerin.") -> None:
        self.data.chapter("de", "01_verbs.tsv", f"verbs_0001\tsein\t\tEigenschaft\t{example}")

    def target(self, example: str) -> validate_data.Report:
        self.data.chapter("es", "01_verbs.tsv", f"verbs_0001\tser\t\tunregelmäßig\t{example}")
        return self.data.validate()

    def test_one_gap_is_valid(self) -> None:
        self.master()
        report = self.target("{Soy} profesora.")
        self.assertClean(report)
        self.assertEqual(report.warnings, [])

    def test_gap_with_alternatives_and_inside_a_word(self) -> None:
        self.master()
        self.assertClean(self.target("{Soy | Estoy} aquí."))
        self.assertClean(self.target("Nosotros {s}omos de aquí."))

    def test_missing_gap_is_an_error(self) -> None:
        self.master()
        self.assertError(self.target("Soy profesora."), "has 0 gaps, word lists need exactly one")

    def test_two_gaps_are_an_error(self) -> None:
        self.master()
        self.assertError(self.target("{Soy} {profesora}."), "has 2 gaps, word lists need exactly one")

    def test_broken_marks_are_errors(self) -> None:
        self.master()
        self.assertError(self.target("{Soy profesora."), "'{' at position 1 is never closed")
        self.assertError(self.target("Soy} profesora."), "'}' at position 4 has no '{'")
        self.assertError(self.target("{Soy {muy}} alta."), "is inside another gap")
        self.assertError(self.target("{ } profesora."), "is empty or has an empty answer")
        self.assertError(self.target("{Soy | } profesora."), "is empty or has an empty answer")

    def test_native_language_has_no_gaps(self) -> None:
        self.master("Ich {bin} Lehrerin.")
        self.assertError(self.target("{Soy} profesora."), "only allowed in target languages")


class ExtraGapFileTests(ValidatorTestCase):
    def setUp(self) -> None:
        super().setUp()
        self.data.chapter("de", "01_verbs.tsv", "verbs_0001\tbringen\t\tzum Sprecher\tBring mir Wasser.")
        self.data.chapter("es", "01_verbs.tsv", "verbs_0001\ttraer\t\tunregelmäßig\t{Tráeme} agua.")

    def gaps(self, *rows: str, lang: str = "es", name: str = "01_verbs.tsv") -> validate_data.Report:
        self.data.write(f"{lang}/A1/gaps/{name}", "id\tsentence\n" + "".join(row + "\n" for row in rows))
        return self.data.validate()

    def test_valid_extra_sentences(self) -> None:
        report = self.gaps("verbs_0001\t¿Me {traes} agua?", "verbs_0001\tTe {traigo} agua.")
        self.assertClean(report)
        self.assertEqual(report.warnings, [])
        self.assertTrue(any("2 extra gap sentences" in n for n in report.notes))

    def test_unknown_id_and_missing_chapter(self) -> None:
        self.assertError(self.gaps("verbs_0009\t¿Me {traes} agua?"), "id verbs_0009 is not in A1/01_verbs.tsv")
        self.assertError(self.gaps("verbs_0001\t¿Me {traes} agua?", name="02_food.tsv"), "no chapter file A1/02_food.tsv")

    def test_gap_rules_apply(self) -> None:
        self.assertError(self.gaps("verbs_0001\t¿Me traes agua?"), "has 0 gaps")
        self.assertError(self.gaps("verbs_0001\t¿Me {traes} {agua}?"), "has 2 gaps")
        self.assertError(self.gaps("verbs_0001\t¿Me {traes agua?"), "is never closed")

    def test_duplicate_sentences(self) -> None:
        self.assertError(self.gaps("verbs_0001\tTráeme {agua}."), "already used for this word")  # same as main
        self.assertError(self.gaps("verbs_0001\t¿Me {traes} agua?", "verbs_0001\t¿Me traes {agua}?"),
                         "already used for this word")

    def test_header_empty_file_and_native(self) -> None:
        self.data.write("es/A1/gaps/01_verbs.tsv", "id\tword\n")
        self.assertError(self.data.validate(), "header must be")
        self.assertError(self.gaps(), "file has no sentences")
        self.assertError(self.gaps("verbs_0001\tBring {mir} Wasser.", lang="de"), "only allowed in target languages")


PACK = ("key\tvalue\ntitle\tser und estar\nrule\tZwei Verben.\n"
        "mistake\tEstoy profesora.\ncorrection\tSoy profesora.\nforms_header\tser | estar\n")
FORMS = "label\tforms\nyo\tsoy | estoy\ntú\teres | estás\n"
EXERCISE_HEADER = "id\tstage\tprompt\tcue\tchoices\tanswer\ttranslation\texplanation\twords\n"
W = "people_0001"
EXERCISES = [
    f"ser_estar_0001\texample\t{{Soy}} de Alemania.\t\t\t\tIch bin aus Deutschland.\t\t{W}",
    f"ser_estar_0002\texample\tEl hombre {{es}} médico.\t\t\t\tDer Mann ist Arzt.\tBeruf → ser\t{W}",
    f"ser_estar_0003\texample\tHoy {{estoy}} cansada.\t\t\t\tHeute bin ich müde.\t\t{W}",
    f"ser_estar_0004\trecognize\tEl hombre {{es}} simpático.\t\tes | está\t\tDer Mann ist nett.\tEigenschaft → ser\t{W}",
    f"ser_estar_0005\tcomplete\tTú {{eres}} mi amigo.\tser\t\t\tDu bist mein Freund.\ttú → eres\t{W}",
    f"ser_estar_0006\tapply\tIch bin ein Mann.\t\t\tSoy un hombre. | Yo soy un hombre.\t\tyo → soy\t{W}",
]


class GrammarTests(ValidatorTestCase):
    def setUp(self) -> None:
        super().setUp()
        self.data.chapter("de", "02_people.tsv", "people_0001\tder Mann\t\tmännliche Person\tDer Mann liest.")
        self.data.chapter("es", "02_people.tsv", "people_0001\tel hombre\t\tmaskulin\tEl {hombre} lee.")

    def pack(self, *rows: str, pack: str = PACK, forms: str | None = FORMS, folder: str = "02_ser_estar",
             lang: str = "es") -> validate_data.Report:
        base = f"{lang}/A1/grammar/{folder}"
        self.data.write(f"{base}/pack.tsv", pack)
        if forms is not None:
            self.data.write(f"{base}/forms.tsv", forms)
        self.data.write(f"{base}/exercises.tsv", EXERCISE_HEADER + "".join(row + "\n" for row in rows))
        return self.data.validate()

    def test_valid_pack_and_its_chapter(self) -> None:
        report = self.pack(*EXERCISES)
        self.assertClean(report)
        self.assertEqual(report.warnings, [])
        self.assertTrue(any("1 grammar packs with 6 exercises" in n for n in report.notes))
        self.assertTrue(any("grammar pack A1/02_ser_estar appears in A1 02_people" in n for n in report.notes))

    def test_chapter_is_where_80_percent_of_the_words_are_introduced(self) -> None:
        self.data.chapter("de", "05_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.")
        self.data.chapter("es", "05_family.tsv", "family_0001\tla madre\t\tfeminin\tMi {madre}.")
        rows = [row.replace(W, f"{W} | family_0001") for row in EXERCISES]  # 50 % of the words are in 05
        self.assertTrue(any("appears in A1 05_family" in n for n in self.pack(*rows).notes))

    def test_key_words_move_the_pack_and_must_exist(self) -> None:
        self.data.chapter("de", "05_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.")
        self.data.chapter("es", "05_family.tsv", "family_0001\tla madre\t\tfeminin\tMi {madre}.")
        report = self.pack(*EXERCISES, pack=PACK + "key_words\tfamily_0001\n")
        self.assertClean(report)
        self.assertTrue(any("appears in A1 05_family" in n for n in report.notes))
        self.assertError(self.pack(*EXERCISES, pack=PACK + "key_words\tfood_0009\n"), "key word id food_0009 does not exist")

    def test_same_sentence_twice_in_a_pack(self) -> None:
        twice = f"ser_estar_0007\tapply\tIch bin aus Deutschland.\t\t\tSoy de Alemania.\t\tser\t{W}"
        self.assertError(self.pack(*EXERCISES, twice), "the sentence 'Soy de Alemania.' is already used in ser_estar_0001")
        again = f"ser_estar_0007\tcomplete\t¿{{Soy}} de Alemania?\t\t\t\tBin ich aus Deutschland?\tser\t{W}"
        self.assertError(self.pack(*EXERCISES, again), "already used in ser_estar_0001")  # punctuation does not count

    def test_pack_info_rules(self) -> None:
        self.assertError(self.pack(*EXERCISES, pack=PACK.replace("rule\tZwei Verben.\n", "")), "missing or empty: rule")
        self.assertError(self.pack(*EXERCISES, pack=PACK + "chapter\tpeople\n"), "unknown key 'chapter'")

    def test_forms_table(self) -> None:
        self.assertError(self.pack(*EXERCISES, forms=None), "has forms_header but forms.tsv is missing")
        self.assertError(self.pack(*EXERCISES, forms="label\tforms\nyo\tsoy\n"), "needs a label and 2 forms")
        no_header = PACK.replace("forms_header\tser | estar\n", "")
        self.assertError(self.pack(*EXERCISES, pack=no_header), "forms.tsv needs forms_header")
        (self.data.root / "es/A1/grammar/02_ser_estar/forms.tsv").unlink()  # left over from the cases above
        self.assertClean(self.pack(*EXERCISES, pack=no_header, forms=None))  # a pack without a table

    def test_folder_and_ids(self) -> None:
        self.assertError(self.pack(*EXERCISES, folder="ser_estar"), "folder name must be NN_<rule>")
        self.assertError(self.pack(*EXERCISES, folder="02_ser"), "id 'ser_estar_0001' must be ser_<NNNN>")
        self.assertError(self.pack(*EXERCISES, EXERCISES[3]), "id ser_estar_0004 is used twice")

    def test_stage_counts(self) -> None:
        self.assertError(self.pack(*EXERCISES[1:]), "needs 3-5 examples, found 2")
        self.assertError(self.pack(*EXERCISES[:5]), "needs at least one apply exercise")
        self.assertError(self.pack(*EXERCISES, f"ser_estar_0007\tread\tX.\t\t\t\t\t\t{W}"), "unknown stage 'read'")

    def test_stage_rules(self) -> None:
        base = EXERCISES[:3] + EXERCISES[4:]
        r = "ser_estar_0009"
        cases = [
            (f"{r}\trecognize\tEs simpático.\t\tes | está\t\tEr ist nett.\tser\t{W}", "recognize needs exactly one gap"),
            (f"{r}\trecognize\t{{Es}} simpático.\t\tEs\t\tEr ist nett.\tser\t{W}", "at least two different choices"),
            (f"{r}\trecognize\t{{Es}} simpático.\t\tson | está\t\tEr ist nett.\tser\t{W}", "'Es' is not among the choices"),
            (f"{r}\trecognize\t{{Es}} simpático.\t\tEs | Está\tEs\tEr ist nett.\tser\t{W}", "only apply exercises have an answer"),
            (f"{r}\trecognize\t{{Es}} simpático.\t\tEs | Está\t\t\tser\t{W}", "recognize needs a translation"),
            (f"{r}\trecognize\t{{Es}} simpático.\t\tEs | Está\t\tEr ist nett.\t\t{W}", "recognize needs a short explanation"),
            (f"{r}\tcomplete\tTú eres mi amigo.\tser\t\t\tDu bist mein Freund.\tser\t{W}", "complete needs at least one gap"),
            (f"{r}\tcomplete\tTú {{eres}} mi amigo.\t\teres | es\t\tDu bist mein Freund.\tser\t{W}", "only recognize exercises have choices"),
            (f"{r}\tapply\tIch {{bin}} ein Mann.\t\t\tSoy un hombre.\t\tser\t{W}", "apply prompts are native sentences"),
            (f"{r}\tapply\tIch bin ein Mann.\t\t\t\t\tser\t{W}", "apply needs its solutions"),
            (f"{r}\tapply\tIch bin ein Mann.\t\t\tSoy un hombre.\tIch bin ein Mann.\tser\t{W}", "leave translation empty"),
            (f"{r}\tapply\tIch bin ein Mann.\t\t\t{{Soy}} un hombre.\t\tser\t{W}", "answer must not contain gap marks"),
            (f"{r}\texample\t{{Soy}} de aquí.\t\t\t\t\t\t{W}", "example needs a translation"),
            (f"{r}\tcomplete\tTú {{eres mi amigo.\t\t\t\tDu.\tser\t{W}", "is never closed"),
            (f"{r}\tcomplete\tTú {{eres}} mi amigo.\tser\t\t\tDu bist mein Freund.\tser\t", "words must name the word list ids"),
            (f"{r}\tcomplete\tTú {{eres}} mi amigo.\tser\t\t\tDu bist mein Freund.\tser\t{W} | food_0009", "word id food_0009 does not exist"),
        ]
        for row, error in cases:
            with self.subTest(error=error):
                self.assertError(self.pack(*base, EXERCISES[3], row), error)

    def test_pack_whose_words_are_unknown_never_appears(self) -> None:
        rows = [row.replace(W, "people_0001 | x_0001 | x_0002") for row in EXERCISES]
        self.assertError(self.pack(*rows), "less than 80 % of its words exist")

    def test_several_gaps_and_gaps_inside_words_are_allowed(self) -> None:
        row = f"ser_estar_0007\tcomplete\tNosotros habl{{amos}} y {{somos}} amigos.\t\t\t\tWir sprechen und sind Freunde.\tser\t{W}"
        self.assertClean(self.pack(*EXERCISES, row))

    def test_native_language_has_no_packs(self) -> None:
        self.assertError(self.pack(*EXERCISES, lang="de"), "only allowed in target languages")


class CommandLineTests(ValidatorTestCase):
    def test_exit_codes_and_summary(self) -> None:
        self.data.chapter("de", "01_family.tsv", "family_0001\tdie Mutter\t\tweibliches Elternteil\tSatz.")
        output = io.StringIO()
        with redirect_stdout(output):
            self.assertEqual(validate_data.main([str(self.data.root)]), 0)
        self.assertIn("de: 1 words in 1 chapters", output.getvalue())

        self.data.chapter("de", "02_food.tsv", "food_0001\tdas Brot\t\tBrot aus Mehl\tSatz.")
        with redirect_stdout(io.StringIO()):
            self.assertEqual(validate_data.main([str(self.data.root)]), 1)


if __name__ == "__main__":
    unittest.main()
