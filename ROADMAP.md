<!-- STATUS:BEGIN -->
## Status
- **Meilenstein:** Grammar packs G-R1–G-R3 – forms table and form tasks, placement and unlocking by words (80 %), translations, explanations, marked mistakes, reward message; ser/estar revised (appears in A1 11 home)
- **Nächster Schritt:** Frédéric tests ser/estar again (TESTPLAN.md, grammar revision); after that G-M4 (A1 content)
- **Wartet auf Go:** yes – Frédéric's test of the revised ser/estar pack
- **Stand:** 2026-12-14, branch `valkyrie/grammatik`
<!-- STATUS:END -->

# Roadmap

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
- [ ] G-M4 – content: the A1 packs (in two blocks); ser/estar: mention the two typical exceptions briefly (estar muerto; ser for the place of events, e.g. `La fiesta es en mi casa.`)
- [ ] G-M5 – content: the A2 packs (in two blocks)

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

**Rule list (starting point only; the chapter column was the first idea, the real chapter is computed from the words):**

| Level | Rule | Chapter (pack no.) | Example gap |
|---|---|---|---|
| A1 | Article and gender | 02 people (1) | `{La} mesa es nueva.` |
| A1 | ser and estar | 02 people (2) | `Hoy {estoy} cansado. / {Soy} profesora.` |
| A1 | Present tense of regular verbs (-ar, -er, -ir) | 03 basic verbs (1) | `Nosotros habl{amos} español.` |
| A1 | Important irregular verbs (ir, hacer, querer, poder) | 03 basic verbs (2) | `{Voy} al cine.` |
| A1 | Plural of nouns and adjectives | 04 numbers (1) | `Las casas son {blancas}.` |
| A1 | Possessives | 05 family (1) | `{Mi} hermano y {sus} hijos.` |
| A1 | Question words and negation | 06 questions (1) | `¿{Dónde} vives? – {No} vivo aquí.` |
| A1 | gustar | 10 drinks and meals (1) | `Me {gustan} las fresas.` |
| A1 | tener and hay | 11 home (1) | `En la nevera {hay} leche.` |
| A1 | Reflexive verbs | 12 daily routine (1) | `{Me} levanto a las siete.` |
| A1 | Future with ir a + infinitive | 21 free time (1) | `{Voy a} viajar mañana.` |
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
