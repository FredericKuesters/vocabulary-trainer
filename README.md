# Smart Flashcard Vocabulary Trainer (C++20)

An advanced, logistically planned vocabulary training application based on the **Leitner flashcard system** (boxes 0–6), fed exclusively by the project's own word lists.

> **Status: v0.3.0 – a playable Spanish ⇄ German trainer for levels A1 and A2, with gap texts and grammar packs for A1.** Grammar for A2 and more levels follow.  
> *Code, comments and UI are in English.*

## 🧠 Development Methodology & Learning Focus

This repository acts as an educational project to understand complex state behaviors and data routing:

* **The Process:** I mapped out the system's operational logic (Leitner algorithms, blitz mode, structure transitions). I then used AI tools to generate the underlying code templates, allowing me to focus heavily on debugging, edge-case testing, and code reading.
* **Educational Comments:** The extensive comments within the code are intentionally placed to document my learning curve and ensure I can completely dissect how the data models behave.
* **My Role:** Logical Framework Design, Integration Testing, and System Review.

## 🚀 Key Features (Current Implementation)

* **Leitner Boxes 0–6:** New words start in box 0. A correct answer moves a word up one box (max. 6), a wrong answer sends it back to box 1 – a word in box 0 stays in box 0.
* **Language Profiles:** No language is wired into the code. Each language has a profile `data/<code>/language.tsv` (name, articles, article rule, accepted spellings, accents). Target languages are detected from the `data/<code>/` folders; the native language of the master lists is German. Spanish ships today.
* **Two Directions:** target → native (e.g. ES → DE) and native → target, chosen in the main menu, each with its own progress. The target language can be switched in the main menu.
* **Fair Answer Checking** (rules come from the profile of the answer language):
  * Case and extra spaces never matter; a word may have several valid answers (`das Auto | der Wagen`).
  * German (`answer_article optional`, spellings `ä=ae …`): the article may be left out, `ae/oe/ue/ss` count as `ä/ö/ü/ß`.
  * Spanish (`answer_article required`, accents `á=a …`): article and accents count; a missing accent is reported as "almost" and counts as wrong.
* **My Words:** The user's own word list per language pair – learn, add, edit and delete words. Always available, stored privately in `user/` (never committed).
* **Meaning Pairs and Collisions:** A word with two meanings is asked with a short note, e.g. "sein (dauerhaft)" / "sein (vorübergehend)". If two cards share the same question (el tiempo = das Wetter / die Zeit), every fitting answer counts.
* **Hints and Examples:** `?` shows a hint that never reveals the answer. Before answering only the example sentence in the question language is shown, the one in the answer language afterwards.
* **Progress in Percent:** sum of boxes / (number of words × 6), shown per direction.
* **Level Mode:** Choose level → chapter → *Learn a round* (17 words, lowest boxes first) or *Learn one box*. All chapters of all levels form one chain. Chapter 1 is free; a chapter k unlocks up to k + (lowest box in k), so chapter 1 completely in box 6 unlocks chapters 1–7. Newly unlocked chapters and levels are announced after a round and stay unlocked. Progress in percent per chapter, level and language, separately per direction. The word lists are read-only; only `progress/` is written.
* **Gap texts:** In every chapter, *Gap text round* shows the example sentences with the word missing (`___ profesora.`) and the German word (`sein (dauerhaft)`). New gaps (boxes 0–1): choose from 4 words of the chapter; from box 2: type the word. Gap texts have their own boxes per word (`progress/es_gap.tsv`) and do not change the word percentages or the unlocking.
* **Grammar packs:** Chapters can have grammar packs (menu item 4): a short rule in German with a table of forms, examples with translation and a typical mistake, then exercises – *forms* (pick the form from the table), *recognize* (choose the right form), *complete* (type the missing forms) and *translate*. After every answer a short reason is shown (`tú → eres`); wrong words of a translation are marked with `»…«`. A pack appears in the chapter from which 80 % of its words are introduced and unlocks when 80 % of its words are in box 1 or higher; a new pack is announced after the round and marked `NEW`. Own boxes per exercise (`progress/es_grammar.tsv`).
* **Planned:** *Blitz Mode* (rapid randomized review).

## 🛠️ Tech Stack & Current Architecture

* **Core Application:** C++20 (Developed and tested using CLion)
* **Architecture:** `src/Engine/` (pure logic), `src/Storage/` (file access), `src/Presentation/` (console UI). Engine and Storage form the `trainer_core` library used by the app and the tests.
  * *Engine:* Leitner boxes 0–6, answer checking from language profiles, collisions, progress percentages, My Words model, study items, Level Mode chain, unlocking and rounds.
  * *Storage:* TSV reader/writer, language profiles and master word lists (`data/`), progress and unlock files (`progress/`), My Words (`user/`).
  * *Presentation:* main menu, Level Mode, My Words and the quiz – all stream based, so whole sessions are tested automatically.
* **Data Layer:** Tab-separated files with a header line (see *Data files* below).
* **Build & Tests:** CMake (3.20+) with CTest.

## 📥 Build & Run

### Requirements
* C++20 compiler (GCC 11+ or Clang 13+)
* CMake 3.20 or newer

### Build and start
```bash
cmake -S . -B build
cmake --build build
./build/vocabulary_trainer            # uses the project folder of this checkout
./build/vocabulary_trainer /my/folder # or another folder with data/, user/ and progress/
```

### Run the tests
```bash
ctest --test-dir build --output-on-failure
```
CTest also runs the data validator (needs Python 3). It can be run on its own:
```bash
python3 tools/validate_data.py          # checks data/, exit code 1 on errors
```

## 🎮 Using the trainer

**Main menu**
```
Language: Spanish (ES)   Direction: ES -> DE
Level Mode: 12 % (A1 18 %)   |   My Words: 3 words, 17 %

1. Level Mode   2. My Words   3. Switch direction   4. Switch language
[q] Quit  [m] Main menu  [l] Level  [c] Chapter
```
* *Switch direction* toggles ES → DE and DE → ES; each direction has its own progress and its own unlocked chapters.
* Type the number of a menu item; `0` always goes back one step. To end the program, type `q` (or `Ctrl+D`); the main menu has no quit number. Other letters never break the program.
* **Shortcuts** (shown at the end of every menu): `q` quit, `m` main menu, `l` chapter list of the current level, `c` menu of the current chapter. Without a previous visit, `l`/`c` open the highest unlocked level/chapter. Progress is saved after every round and every change, so a jump never loses answers. Forms (adding or editing a word), the search line and yes/no questions take plain text, so letters there are never shortcuts.

**Level Mode**
1. Choose a level (locked levels show `[locked]`), then an unlocked chapter.
2. *Learn a round* asks 17 words of the chapter, lowest boxes first. *Learn one box* asks every word of one box.
3. Answer the word; type `?` for a hint. Words with two meanings show a note, e.g. `sein (vorübergehend)`. To leave a round early, type a shortcut with a slash: `/q`, `/m`, `/l`, `/c` (a plain letter is an answer here). Answered words are saved; the current word is not graded.
4. After the round you see your result, the chapter's new percentage and newly unlocked chapters, e.g. `*** Chapter 02 People (A1) unlocked! ***`.
5. *Gap text round* (menu item 3): fill the gap in up to 17 sentences, lowest gap boxes first. Type the number of a word (boxes 0–1) or the word itself (from box 2); `?` shows the hint, `/q`, `/m`, `/l`, `/c` leave the round. After each answer the full sentence is shown.
```
Sentence: Una ___, por favor.
Word: das Bier
1. cerveza   2. leche   3. cuchara   4. cuenta
Your choice (1-4) [? for a hint]: 1
Correct!
```
6. *Grammar* (menu item 4): choose an unlocked pack; it starts with the rule and the table of forms, then *Practise* asks up to 10 tasks (at most 4 forms, then recognize → complete → translate, lowest boxes first). `?` shows the rule and the table again. Translations ignore case and punctuation; missing accents count as wrong.
```
Choose: La sopa ___ fría.
        (Die Suppe ist kalt.)
1. es   2. está
Your choice (1-2) [? for the rule]: 2
Correct! La sopa está fría.
-> Zustand (gerade kalt) → estar
```

**My Words**
* Add your own word pairs (both words required, hint and two example sentences optional), edit or delete them (with `y/n` confirmation), and learn them box by box in both directions.
* To edit or delete, search a word (empty = all) and pick it by number; `>` / `<` turn the pages of long lists.

**Answer tips**
* German answers: the article may be left out; `ae/oe/ue/ss` are fine for `ä/ö/ü/ß`.
* Spanish answers: write the article (`el perro`); accents count – a missing accent is reported as "almost".
* Several answers can be right: `el coche | el carro`, or both cards of a collision such as `el tiempo` → *das Wetter* / *die Zeit*.

## 🗂️ Data files

| Path | Content | In Git |
|---|---|---|
| `data/<lang>/language.tsv` | Language profile (`key`, `value`): `name`, `article`, `answer_article` (required/optional), `spelling` (`ä=ae`), `accent` (`á=a`) | yes (CC BY-NC 4.0) |
| `data/<lang>/<level>/<NN_topic>.tsv` | Master word lists (`id`, `word`, `context`, `hint`, `example_sentence`; `context` only for meaning pairs; target sentences mark the asked word as a gap, e.g. `{Soy} profesora.`); level and chapter come from the path | yes (CC BY-NC 4.0) |
| `data/<lang>/<level>/gaps/<NN_topic>.tsv` | Extra gap sentences for words of the chapter (`id`, `sentence`), e.g. `¿Me {traes} un vaso de agua?`; the gap text round picks one sentence per word at random | yes (CC BY-NC 4.0) |
| `data/<lang>/<level>/grammar/<NN_rule>/` | Grammar pack: `pack.tsv` (title, rule, typical mistake, columns of the table), `forms.tsv` (table of forms) and `exercises.tsv` (examples and exercises with translation, explanation and the word IDs they use) | yes (CC BY-NC 4.0) |
| `user/my_words_<target>_<native>.tsv` | My Words (`id`, `<target>_word`, `<native>_word`, `hint`, `<target>_example`, `<native>_example`), IDs `custom_0001…` | no |
| `progress/<from>_<to>.tsv` | Box per word ID and direction (`id`, `box`), e.g. `es_de.tsv`, `de_es.tsv` | no |
| `progress/<from>_<to>_unlock.tsv` | Highest unlocked Level Mode chapter per direction (`key`/`value`: `level`, `topic`) | no |
| `progress/<target>_gap.tsv` | Gap text box per word ID (`id`, `box`), e.g. `es_gap.tsv`; shared by both directions | no |
| `progress/<target>_grammar.tsv` | Box per grammar exercise ID (`id`, `box`), e.g. `es_grammar.tsv`; shared by both directions | no |

**Adding a language:** create `data/<code>/language.tsv` (and later its word lists) – no code changes needed.

**Word lists so far:** A1 and A2 in German (master) and Spanish – 24 topic chapters per level, 1,329 entries in total. A1: 602 entries (25 per chapter, 26 in two chapters with meaning pairs). A2: 727 entries (about 30 per chapter, e.g. relationships, services, environment, work, celebrations, connectors); IDs continue per topic across levels (A2 `family` starts at `family_0026`). Words with two meanings get a note, e.g. *der Freund (Freundschaft)* → el amigo and *der Freund (Partner)* → el novio. Topics, selection, hints and example sentences are the project's own work; no official exam lists were used. Spanish uses European Spanish first, common Latin American variants are accepted as alternatives (`el coche | el carro`).

Files that cannot be read are reported and never overwritten.

## 📄 License

* **Source code:** PolyForm Noncommercial License 1.0.0 (see [`LICENSE`](LICENSE)).
* **Word lists and other content (`data/`):** CC BY-NC 4.0 (see [`LICENSE-DATA`](LICENSE-DATA)).
* Commercial use is not permitted. Versions up to and including v0.3.0 were released under MIT (code) and CC BY 4.0 (data) and stay under those licenses.

## 🚧 Roadmap

Done for v0.1 (the transition from a monolithic script to a layered, tested application):

- [x] **Architectural Separation (UI vs. Logic):** Redesigning the core structure by applying the multi-layer architecture used in my *Household Planner* project (separating into strict UI Presentation and Core Engine layers).
- [x] **Online Generator Removed:** The experimental Python/API generator was dropped. Vocabulary now comes only from the project's own word database.
- [x] **New Data Format:** Tab-separated files with shared term IDs; progress stored separately per direction; the old `#` format was removed.
- [x] **My Words:** Own word list with two learning directions.
- [x] **Level Mode / Linguistic Categorization:** Training by CEFR level and topic chapters instead of grinding through whole Leitner boxes.

Done after v0.1:

- [x] **Menu navigation:** shortcuts `q`, `m`, `l`, `c` in every menu, `/q` … in the quiz, `0` always goes back.
- [x] **A2 word lists:** 24 chapters in German and Spanish, with new meaning pairs (Freund, bringen, finden, leihen, Decke, Schloss).
- [x] **Gap texts:** every Spanish example sentence marks its word as a gap; gap text rounds with choices or typing and their own boxes.
- [ ] **Grammar packs:** menu, unlocking and exercises done; the packs for A1 and A2 follow (one sample pack: ser and estar).

### Ideas after v0.1
- Chapter names in the target language (e.g. "Saludos" instead of "Greetings").
- B1 and higher levels (German master first, then Spanish, about 40 words per chapter).
- More meaning pairs in A1: *das Glas*, *die Rechnung*, *die Ecke*.
- Blitz Mode.
