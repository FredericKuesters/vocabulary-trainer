# Smart Flashcard Vocabulary Trainer (C++20)

An advanced, logistically planned vocabulary training application based on the **Leitner flashcard system** (boxes 0–6), fed exclusively by the project's own word lists.

> **Status: Active Development / Major Refactoring Phase (WIP)**  
> *Note: Code, comments and UI are in English. The project is undergoing a structural overhaul to fix broken features and optimize the architecture.*

## 🧠 Development Methodology & Learning Focus

This repository acts as an educational project to understand complex state behaviors and data routing:

* **The Process:** I mapped out the system's operational logic (Leitner algorithms, blitz mode, structure transitions). I then used AI tools to generate the underlying code templates, allowing me to focus heavily on debugging, edge-case testing, and code reading.
* **Educational Comments:** The extensive comments within the code are intentionally placed to document my learning curve and ensure I can completely dissect how the data models behave.
* **My Role:** Logical Framework Design, Integration Testing, and System Review.

## 🚀 Key Features (Current Implementation)

* **Leitner Boxes 0–6:** New words start in box 0. A correct answer moves a word up one box (max. 6), a wrong answer sends it back to box 1 – a word in box 0 stays in box 0.
* **Two Directions:** Spanish → German and German → Spanish, chosen in the main menu, each with its own progress.
* **Fair Answer Checking:**
  * Case and extra spaces never matter; a word may have several valid answers (`das Auto | der Wagen`).
  * ES → DE: the German article is optional and `ae/oe/ue/ss` count as `ä/ö/ü/ß`.
  * DE → ES: the Spanish article and accents count; a missing accent is reported as "almost" and counts as wrong.
* **My Words:** The user's own word list – learn, add, edit and delete words. Always available, stored privately in `user/` (never committed).
* **Hints and Examples:** `?` shows a hint that never reveals the answer. Before answering only the example sentence in the question language is shown, the one in the answer language afterwards.
* **Progress in Percent:** sum of boxes / (number of words × 6), shown per direction.
* **Planned:** *Level Mode* (CEFR A1–C2 chapters from the project's own word lists, unlocked step by step) and *Blitz Mode* (rapid randomized review).

## 🛠️ Tech Stack & Current Architecture

* **Core Application:** C++20 (Developed and tested using CLion)
* **Architecture:** `src/Engine/` (pure logic), `src/Storage/` (file access), `src/Presentation/` (console UI). Engine and Storage form the `trainer_core` library used by the app and the tests.
  * *Engine:* Leitner boxes 0–6, answer checking (ES→DE / DE→ES), progress percentage, My Words model, study items.
  * *Storage:* TSV reader/writer, master word lists (`data/`), progress files (`progress/`), My Words (`user/`).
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

## 🗂️ Data files

| Path | Content | In Git |
|---|---|---|
| `data/<lang>/<level>/<NN_topic>.tsv` | Master word lists (`id`, `word`, `hint`, `example_sentence`); level and chapter come from the path | yes (CC BY 4.0) |
| `user/my_words_<lang>.tsv` | My Words (`id`, `<lang>_word`, `de_word`, `hint`, `<lang>_example`, `de_example`), IDs `custom_0001…` | no |
| `progress/es_de.tsv`, `progress/de_es.tsv` | Box per word ID and direction (`id`, `box`) | no |

Files that cannot be read are reported and never overwritten.

## 📄 License

* **Source code:** MIT License (see [`LICENSE`](LICENSE)).
* **Word lists (`data/`):** CC BY 4.0 (see [`data/LICENSE`](data/LICENSE)).

## 🚧 Current Major Challenges & Roadmap (Refactoring Goals)

The project is currently in a critical refactoring phase to transition from a monolithic script into a scalable application. The main objectives are:

- [x] **Architectural Separation (UI vs. Logic):** Redesigning the core structure by applying the multi-layer architecture used in my *Household Planner* project (separating into strict UI Presentation and Core Engine layers).
- [x] **Online Generator Removed:** The experimental Python/API generator was dropped. Vocabulary now comes only from the project's own word database.
- [x] **New Data Format:** Tab-separated files with shared term IDs; progress stored separately per direction; the old `#` format was removed.
- [x] **My Words:** Own word list with two learning directions.
- [ ] **Level Mode / Linguistic Categorization:** Training by CEFR level and topic chapters instead of grinding through whole Leitner boxes.
