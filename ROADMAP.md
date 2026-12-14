<!-- STATUS:BEGIN -->
## Status
- **Meilenstein:** Gap texts – Phase 1 for extra gap sentences (several sentences per word) done; M1–M3 done
- **Nächster Schritt:** Frédéric decides on the extra gap sentence plan (open questions); then M3b, before M4
- **Wartet auf Go:** yes – decisions on extra gap sentences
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
- [x] Phase 1b – plan for extra gap sentences (waiting for decisions)
- [ ] M3b – extra gap sentences: file `data/<lang>/<level>/gaps/<NN_topic>.tsv` (`id`, `sentence`), loader, validator; the 9 rewritten sentences move there, the main sentences get their original form back
- [ ] M4 – engine: gap items, 4 choices from the same chapter, mode by gap box, own gap progress
- [ ] M5 – chapter menu "Gap text round", quiz with choices or typing, README and test plan
- Done in M3: a target sentence without exactly one gap is a validator error.

Decisions: gaps `{…}` in target sentences only, split expressions rewritten into one gap, own gap boxes
(`progress/<target>_gap.tsv`, no effect on word percentages and unlocking), choices in boxes 0–1 and typing
from box 2, the native word (with context) is shown with the gap.

**Reuse by the grammar packs (item 4):** the gap format is not tied to word lists. `src/Engine/GapText.h`
parses any text with gaps: several gaps per text, gaps inside a word (verb endings: `habl{amos}`), and
alternatives (`{es | está}`). Grammar packs keep their own files and rules (e.g. ser/estar or endings) but use
the same marks, parser and later the same gap quiz; only word list sentences are limited to one gap.

## 4.–8. Later
Grammar packs, listening, dictation, phone/web version, speaking.
