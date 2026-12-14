<!-- STATUS:BEGIN -->
## Status
- **Meilenstein:** Item 3 gap texts – Phase 1 (analysis and plan) done; A2 content (M1–M6) tested by Frédéric, PR text ready
- **Nächster Schritt:** Frédéric pushes and merges `valkyrie/a2-inhalte`; he decides on the gap text plan (open questions), then gap texts M1 on `valkyrie/lueckentexte` from `main`
- **Wartet auf Go:** yes – decisions on the gap text plan and merge of A2
- **Stand:** 2026-12-14, branch `valkyrie/a2-inhalte`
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
- [x] Phase 1 – analysis and plan (waiting for decisions)
- [ ] M1 – gap marking `{…}` in target example sentences: format rule, validator, engine parser; examples are shown without braces
- [ ] M2 – mark the gaps in Spanish A1 (script marks exact matches, the rest by hand; split expressions rewritten)
- [ ] M3 – mark the gaps in Spanish A2
- [ ] M4 – engine: gap items, 4 choices from the same chapter, mode by gap box, own gap progress
- [ ] M5 – chapter menu "Gap text round", quiz with choices or typing, README and test plan

## 4.–8. Later
Grammar packs, listening, dictation, phone/web version, speaking.
