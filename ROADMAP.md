<!-- STATUS:BEGIN -->
## Status
- **Meilenstein:** License changed after v0.3.0: code PolyForm Noncommercial 1.0.0, data CC BY-NC 4.0 (README, CLAUDE.md, ROADMAP updated)
- **Nächster Schritt:** Frédéric pushes `valkyrie/license-polyform-nc` and merges it; afterwards the next item on his go (A2 packs, spaced repetition or chapter progress)
- **Wartet auf Go:** yes – push and PR by Frédéric
- **Stand:** 2026-12-21, branch `valkyrie/license-polyform-nc`
<!-- STATUS:END -->

# Roadmap

Lizenz: PolyForm Noncommercial 1.0.0 / CC BY-NC 4.0, bestätigt von Frédéric, 21.12.

New requirements and their order: see [`ANFORDERUNGEN-NEU.md`](ANFORDERUNGEN-NEU.md).
Each item gets its own milestones with Phase 1/2 and Frédéric's go.

## 1. Menu navigation (`valkyrie/menue-navigation`)
- [x] M1 – Shortcut module (`q`, `m`, `l`, `c`) and jump bar
- [x] M2 – Jumps in the main menu and Level Mode; remembered level and chapter
- [x] M3 – Jumps in My Words, language switch and box question; back is `0` everywhere
- [x] M4 – Jumps in the quiz with prefix (`/q` …); answered words are saved before the jump
- [x] Fix after manual test – main menu without "5. Quit"; `5` is an invalid choice

## 2. A2 content
- [x] Phase 1 – analysis and plan
- [x] M1 – validator: numbers continue per topic across levels
- [x] M2 – 24 topics proposed (waiting for approval); Freund/Freundin wording approved
- [x] M3 – German master A2, chapters 01–12 (with Freund/Freundin meaning pairs)
- [x] M4 – German master A2, chapters 13–24 (with the approved A2 meaning pairs)
- [x] M5 – Spanish A2, chapters 01–12 (finden (Meinung) = `parecer | creer | opinar` done)
- [x] M6 – Spanish A2, chapters 13–24, README and test plan

### Meaning pairs collected for later
- Need a change of A1 entries (context note): das Glas (vaso / vidrio), die Rechnung (cuenta / factura), die Ecke (esquina / rincón).
- Approved for A2 (wording in A2 M3 report): bringen (traer / llevar), leihen (prestar / pedir prestado), die Decke (manta / techo), das Schloss (castillo / cerradura), finden (encontrar / parecer). die Nachricht → el mensaje and die Nachrichten → las noticias are two words, no pair.
- Done in M5: finden (Meinung) → `parecer | creer | opinar`. Fits the format (` | ` alternatives); creer and opinar also translate glauben and meinen, so they become collisions (every answer counts).

## 3. Gap texts (`valkyrie/lueckentexte`, planned)
- [x] Phase 1 – analysis and plan; all six recommendations approved
- [x] M1 – gap marking `{…}` in target example sentences: format rule, validator, engine parser; examples are shown without braces
- [x] M2 – mark the gaps in Spanish A1 (script marks exact matches, the rest by hand; split expressions rewritten)
- [x] M3 – mark the gaps in Spanish A2
- [x] Phase 1b – plan for extra gap sentences; all six answers approved
- [x] M3b – extra gap sentences: file `data/<lang>/<level>/gaps/<NN_topic>.tsv` (`id`, `sentence`), loader, validator; the 7 rewritten imperative sentences move there, the main sentences get their original form back (the 2 split expressions keep the rewritten main sentence)
- [x] M4 – engine: gap items, 4 choices from the same chapter, mode by gap box, own gap progress; after an article before the gap the choices keep its gender and number
- [x] M5 – chapter menu "Gap text round", quiz with choices or typing, README and test plan
- Done in M3: a target sentence without exactly one gap is a validator error.

Decisions: gaps `{…}` in target sentences only, split expressions rewritten into one gap, own gap boxes
(`progress/<target>_gap.tsv`, no effect on word percentages and unlocking), choices in boxes 0–1 and typing
from box 2, the native word (with context) is shown with the gap.

**Reuse by the grammar packs (item 4):** the gap format is not tied to word lists. `src/Engine/GapText.h`
parses any text with gaps: several gaps per text, gaps inside a word (verb endings: `habl{amos}`), and
alternatives (`{es | está}`). Grammar packs keep their own files and rules (e.g. ser/estar or endings) but use
the same marks, parser and later the same gap quiz; only word list sentences are limited to one gap.

## 4. Grammar packs (`valkyrie/grammatik`, planned)
- [x] Phase 1 – analysis and plan; rule list, chapters and all seven answers approved
- [x] G-M1 – data format (`data/<target>/<level>/grammar/<NN_rule>/pack.tsv` + `exercises.tsv`), loader, validator, rule in CLAUDE.md; one sample pack (ser and estar)
- [x] G-M2 – engine: pack unlocking per chapter, rounds, checks for the three stages (choice, gaps, sentence), progress `progress/<target>_grammar.tsv`
- [x] G-M3 – chapter menu "Grammar", read a pack, practise round; README and test plan
- [x] Phase 1b – plan for the didactic revision after Frédéric's G-M3 test; approved with one change (placement computed from the words)
- [x] G-R1 – data: forms table (`forms.tsv`), exercise columns `translation`, `explanation`, `words`; no `chapter`/`order` any more; loader, validator (word IDs exist, names the computed chapter); ser/estar pack migrated
- [x] G-R2 – engine: form matching from the table, rounds with up to 4 forms, placement and unlocking by words (80 %), word-by-word comparison for translations
- [x] G-R3 – presentation: forms table after the rule and on `?`, translations shown, explanation and marked mistakes, reward message for new packs; README and test plan
- [x] G-M4 – content: the 36 A1 packs in three blocks (436 exercises), all in their planned chapters
- [ ] G-M5 – content: the A2 packs (postponed after v0.3.0; split the A2 list into small packs first)

Unlocking (revised 2026-12-14, replaces the chapter rule): every example and exercise names the words it
uses. A pack appears in the first chapter of the chain from which 80 % of its words are introduced (computed,
the validator names it) and unlocks when 80 % of its words are in box 1 or higher (better direction per word);
a practised pack stays unlocked. Words may come from any chapter: each pack uses natural sentences. The
columns `chapter` and `order` were dropped; the level folder and `NN_` only group and order the packs.

Decisions (2026-12-14): one folder per pack (`pack.tsv`, `exercises.tsv`); the better lowest box of both
directions counts; an unlocked pack stays unlocked; apply answers ignore punctuation and case, word order
variants are alternatives; rounds of 10 exercises in the order recognize → complete → apply; own percent
per pack (no effect on word percentages).

**Goal (Frédéric, 2026-12-14):** every important grammar rule gets its own gap sentences, e.g. ser/estar,
imperative with pronoun, subjuntivo after connectors. They use the gap format `{…}` and the gap quiz;
grammar sentences may hold several gaps and gaps inside a word (`habl{amos}`). The originals of the split
expressions (`Echo mucho de menos a mi familia.`, `Hoy tienes muy buen aspecto.`) come back here as
sentences with two gaps.

**A1 packs (revised 2026-12-14: more, smaller, easier packs; four packs added on Frédéric's request; the
computed chapter comes from the validator once the sentences exist):**

| No. | Pack | Planned chapter | Computed chapter | Block |
|---|---|---|---|---|
| 01 | tú or usted | A1 01 greetings | A1 01 greetings | 1 ✓ |
| 02 | Subject pronouns (yo, tú, él …) | A1 02 people | A1 02 people | 1 ✓ |
| 03 | Articles el / la, un / una | A1 02 people | A1 02 people | 1 ✓ |
| 04 | ser: forms (soy, eres, es …) | A1 03 basic verbs | A1 03 basic verbs | 1 ✓ |
| 05 | Present tense -ar (hablar, escuchar, necesitar) | A1 03 basic verbs | A1 03 basic verbs | 1 ✓ |
| 06 | tener: forms | A1 03 basic verbs | A1 03 basic verbs | 1 ✓ |
| 07 | Numbers 0–20 | A1 04 numbers | A1 04 numbers | 1 ✓ |
| 08 | Numbers from 21 (veintiuno, treinta y dos, cien) | A1 04 numbers | A1 04 numbers | 1 ✓ |
| 09 | Plural of nouns (dos hermanos) | A1 05 family | A1 05 family | 1 ✓ |
| 10 | Possessives mi / tu / su | A1 05 family | A1 05 family | 1 ✓ |
| 11 | Question words (qué, quién, dónde, cuántos) | A1 06 questions | A1 06 questions | 1 ✓ |
| 12 | porque or por qué | A1 06 questions | A1 06 questions | 1 ✓ |
| 13 | Negation with no | A1 06 questions | A1 06 questions | 1 ✓ |
| 14 | Age with tener (¿Cuántos años tienes?) | A1 06 questions | A1 06 questions | 1 ✓ |
| 15 | Time of day (Es la una, son las tres y media) | A1 07 time | A1 07 time | 2 ✓ |
| 16 | Days and dates (el lunes, en mayo) | A1 08 calendar | A1 08 calendar | 2 ✓ |
| 17 | Gender of nouns (-o / -a and exceptions) | A1 09 food | A1 09 food | 2 ✓ |
| 18 | querer + noun or infinitive | A1 10 drinks and meals | A1 10 drinks and meals | 2 ✓ |
| 19 | Present tense -er / -ir (comer, beber, vivir) | A1 10 drinks and meals | A1 10 drinks and meals | 2 ✓ |
| 20 | gustar (me gusta, me gustan) | A1 10 drinks and meals | A1 10 drinks and meals | 2 ✓ |
| 21 | hay (Hay una mesa en la cocina.) | A1 11 home | A1 11 home | 2 ✓ |
| 22 | estar: forms and place | A1 11 home | A1 11 home | 2 ✓ |
| 23 | hay or estar | A1 11 home | A1 11 home | 2 ✓ |
| 24 | ser and estar (done) | A1 11 home | A1 11 home | – |
| 25 | Reflexive verbs (me levanto) | A1 12 daily routine | A1 12 daily routine | 3 ✓ |
| 26 | Stem changes e→ie, o→ue (quiero, duermo) | A1 12 daily routine | A1 12 daily routine | 3 ✓ |
| 27 | poder + infinitive (own table of forms) | A1 12 daily routine | A1 12 daily routine | 3 ✓ |
| 28 | muy and mucho; ¿Cuánto cuesta? | A1 13 shopping | A1 13 shopping | 3 ✓ |
| 29 | Demonstratives este / esta / estos | A1 13 shopping | A1 13 shopping | 3 ✓ |
| 30 | ir a + place (al, a la) | A1 14 city | A1 14 city | 3 ✓ |
| 31 | Prepositions of place (delante de, al lado de) | A1 16 directions | A1 16 directions | 3 ✓ |
| 32 | Adjective agreement (la camisa roja) | A1 17 clothing and colours | A1 17 clothing and colours | 3 ✓ |
| 33 | tener que + infinitive | A1 19 work | A1 19 work | 3 ✓ |
| 34 | Future with ir a + infinitive | A1 21 free time | A1 21 free time | 3 ✓ |
| 35 | Weather with hacer (hace sol, hace frío) | A1 22 weather and nature | A1 22 weather and nature | 3 ✓ |
| 36 | Adjectives: buen / bueno, gran / grande | A1 24 adjectives | A1 24 adjectives | 3 ✓ |

The folder number is the pack number; `02_ser_estar` is now `24_ser_estar` (its IDs stay `ser_estar_…`).
Decided after block 1: optional `key_words` in `pack.tsv` (a pack appears at the earliest in the chapter of
its key words and needs them in box 1 or higher); set for ser, tener, porque/por qué, negation, age and the
packs of block 2 where a key word exists. No sentence twice in a pack (validator). Recognize exercises with two
grammatical choices get a translation that decides. If a wrong choice is a form that does not exist (vivéis,
dorme, azuls), the explanation names the typical mistake.

**A2 packs (first list, will be split into smaller packs the same way before G-M5):**

| Level | Rule | First idea for the chapter | Example gap |
|---|---|---|---|
| A2 | Comparison (más … que, tan … como) | 03 appearance and character (1) | `Es {más} alto {que} yo.` |
| A2 | Imperative with attached pronoun | 05 basic verbs (1) | `{Tráeme} un vaso de agua.` |
| A2 | Pretérito perfecto (he hablado) | 07 daily routine (1) | `Hoy {he} {comido} pronto.` |
| A2 | Direct and indirect object pronouns | 09 restaurant (1) | `¿La sopa? {La} tomo yo.` |
| A2 | Pretérito indefinido (hablé) and irregular forms | 13 free time (1) | `Ayer {ganamos} tres a uno.` |
| A2 | estar + gerundio | 14 media (1) | `Estoy {viendo} la tele.` |
| A2 | por and para | 15 services (1) | `Gracias {por} todo. / Es {para} ti.` |
| A2 | Imperfecto vs. indefinido | 18 travel (1) | `{Llovía} cuando {salimos}.` |
| A2 | Future tense (hablaré) | 19 weather and nature (1) | `Mañana {lloverá}.` |
| A2 | Subjuntivo after connectors and wishes | 24 connectors (1) | `Ojalá {haga} buen tiempo.` |

## 5. Listening (later)
- Noted 2026-12-14: after a correct answer the full sentence is read aloud with real pronunciation (a reward).
  Every quiz (words, gap texts, grammar) shows the solved sentence in one place (the result step), so the
  speech output can be called there later without changing the quiz logic.

## 6.–8. Later
Dictation, phone/web version, speaking.

## 9. Mini level test (later, noted 2026-12-14)
A short final test per level, unlocked when every chapter of the level is in box 4 or 5. Not planned yet;
see ANFORDERUNGEN-NEU.md item 9.

## 10. More languages (later, noted 2026-12-14)
French, Portuguese, Italian, Polish, Croatian, each with its own milestone series (ANFORDERUNGEN-NEU.md item 10).

**Quick check of the data format (2026-12-14):** mostly ready.
- Language profiles: a language without articles is already allowed (no `article` lines,
  `answer_article optional`); letters like ł ś ż č ć đ š ž are lower-cased correctly; special letters can be
  `accent` rules (only an accent mistake) or stay strict.
- Cases (Polish, Croatian): a table of forms with the cases as rows and singular/plural (or genders) as
  columns works today; gaps inside a word mark endings (`dom{u}`); word lists keep the nominative, gap
  sentences the inflected form.

**Open points (to solve in the series of the first language that needs them):**
1. Several tables per pack (case × number × gender): today one table per pack; e.g. `forms_2.tsv`… or a
   `table` column.
2. Gap text choices for languages without articles: "noun or not" and "same gender and number after an
   article" use the articles of the profile. Polish and Croatian need another source (e.g. an optional
   word class/gender column) or fall back to "inflected or not".
3. Upper case of the first letter of a choice handles only Latin-1 (Ł, Ś, Ž, Č stay lower case): extend
   the UTF-8 helper.
4. Elided articles (`l'acqua`, `l'eau`) and contractions (`au`, `do`, `da`, `del`): the answer check and the
   article detection split at spaces only.
5. Aspect pairs (Polish verbs) fit the meaning pairs with `context`; check the wording rule then.
