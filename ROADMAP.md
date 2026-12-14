<!-- STATUS:BEGIN -->
## Status
- **Meilenstein:** Gap texts M5 – chapter menu "3. Gap text round", choose or type, own progress `progress/es_gap.tsv`; item 3 (gap texts) complete
- **Nächster Schritt:** Frédéric tests the gap texts (TESTPLAN.md, gap texts M5); after that a PR text for `valkyrie/lueckentexte` → `main`
- **Wartet auf Go:** yes – Frédéric's manual test of the gap texts
- **Stand:** 2026-12-14, branch `valkyrie/lueckentexte`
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

## 4. Grammar packs (later, own Phase 1/2)
Unlocking (approved): all words of a chapter out of box 0 → pack 1, out of box 1 → pack 2, and so on.

**Goal (Frédéric, 2026-12-14):** every important grammar rule gets its own gap sentences, e.g. ser/estar,
imperative with pronoun, subjuntivo after connectors. They use the gap format `{…}` and the gap quiz;
grammar sentences may hold several gaps and gaps inside a word (`habl{amos}`). The originals of the split
expressions (`Echo mucho de menos a mi familia.`, `Hoy tienes muy buen aspecto.`) come back here as
sentences with two gaps.

**First list of important rules (proposal, to be agreed in Phase 2):**

| Level | Rule | Example gap |
|---|---|---|
| A1 | Article and gender | `{La} mesa es nueva.` |
| A1 | Plural of nouns and adjectives | `Las casas son {blancas}.` |
| A1 | Present tense of regular verbs (-ar, -er, -ir) | `Nosotros habl{amos} español.` |
| A1 | ser and estar | `Hoy {estoy} cansado. / {Soy} profesora.` |
| A1 | tener and hay | `En la nevera {hay} leche.` |
| A1 | Question words and negation | `¿{Dónde} vives? – {No} vivo aquí.` |
| A1 | Possessives | `{Mi} hermano y {sus} hijos.` |
| A1 | Important irregular verbs (ir, hacer, querer, poder) | `{Voy} al cine.` |
| A1 | gustar | `Me {gustan} las fresas.` |
| A1 | Reflexive verbs | `{Me} levanto a las siete.` |
| A1 | Future with ir a + infinitive | `{Voy a} viajar mañana.` |
| A2 | Pretérito perfecto (he hablado) | `{He} {comido} ya.` |
| A2 | Pretérito indefinido (hablé) and its irregular forms | `Ayer {fui} al médico.` |
| A2 | Imperfecto vs. indefinido | `{Llovía} cuando {salí}.` |
| A2 | Direct and indirect object pronouns | `¿El libro? {Lo} tengo yo.` |
| A2 | Imperative with attached pronoun | `{Tráeme} un vaso de agua.` |
| A2 | por and para | `Gracias {por} todo. / Es {para} ti.` |
| A2 | Comparison (más … que, tan … como) | `Es {más} alto {que} yo.` |
| A2 | Subjuntivo after connectors and wishes (para que, ojalá, espero que) | `Ojalá {haga} buen tiempo.` |
| A2 | estar + gerundio | `Estoy {comiendo}.` |
| A2 | Future tense (hablaré) | `Mañana {lloverá}.` |

## 5.–8. Later
Listening, dictation, phone/web version, speaking.
