# Smart Flashcard Vocabulary Trainer (C++20)

An advanced, logistically planned vocabulary training application based on the scientific **Leitner 6-box flashcard system**, fed exclusively by the project's own word lists.

> **Status: Active Development / Major Refactoring Phase (WIP)**  
> *Note: Code, comments and UI are in English. The project is undergoing a structural overhaul to fix broken features and optimize the architecture.*

## 🧠 Development Methodology & Learning Focus

This repository acts as an educational project to understand complex state behaviors and data routing:

* **The Process:** I mapped out the system's operational logic (Leitner algorithms, blitz mode, structure transitions). I then used AI tools to generate the underlying code templates, allowing me to focus heavily on debugging, edge-case testing, and code reading.
* **Educational Comments:** The extensive comments within the code are intentionally placed to document my learning curve and ensure I can completely dissect how the data models behave.
* **My Role:** Logical Framework Design, Integration Testing, and System Review.

## 🚀 Key Features (Current Implementation)

* **Leitner 6-Box System:** Implements a spaced-repetition framework with 6 sequential boxes to optimize vocabulary retention.
* **Rich Data Processing:** Parses structured vocabulary entries consisting of: *Target Word | Translation | Hint/Clue | Current Box (1-6) | Contextual Example Sentence*.
* **Interactive Learning Modes:**
  * *Standard Box Review:* Learning by selecting specific Leitner boxes (1 to 6).
  * *Blitz Mode (planned):* A rapid-fire review session for quick, randomized vocabulary checks. Not implemented yet.
* **Smart Assist Features:** Provides dynamic hints during a session and displays contextual example sentences upon correct answers to reinforce learning.

## 🛠️ Tech Stack & Current Architecture

* **Core Application:** C++20 (Developed and tested using CLion)
* **Architecture:** `src/Engine/` (pure logic), `src/Storage/` (file access), `src/Presentation/` (console UI). Engine and Storage form the `trainer_core` library used by the app and the tests.
  * *Engine:* Leitner boxes 0–6, answer checking (ES→DE / DE→ES), progress percentage, My Words model, study items.
  * *Storage:* TSV reader/writer, master word lists (`data/`), progress files (`progress/`), My Words (`user/`).
* **Data Layer:** File-based data storage parsing structured text strings containing definitions, hints, and example sentences.
* **Build & Tests:** CMake (3.20+) with CTest.

## 📥 Build & Run

### Requirements
* C++20 compiler (GCC 11+ or Clang 13+)
* CMake 3.20 or newer

### Build and start
```bash
cmake -S . -B build
cmake --build build
cd build && ./vocabulary_trainer
```

### Run the tests
```bash
ctest --test-dir build --output-on-failure
```

## 📄 License

* **Source code:** MIT License (see [`LICENSE`](LICENSE)).
* **Word lists (`data/`):** CC BY 4.0 (see [`data/LICENSE`](data/LICENSE)).

## 🚧 Current Major Challenges & Roadmap (Refactoring Goals)

The project is currently in a critical refactoring phase to transition from a monolithic script into a scalable application. The main objectives are:

- [x] **Architectural Separation (UI vs. Logic):** Redesigning the core structure by applying the multi-layer architecture used in my *Household Planner* project (separating into strict UI Presentation and Core Engine layers).
- [x] **Online Generator Removed:** The experimental Python/API generator was dropped. Vocabulary now comes only from the project's own word database.
- [ ] **Linguistic Categorization:** Overhauling the learning system to allow filtering and training by **specific topics/themes** instead of blindly grinding through entire Leitner boxes.
