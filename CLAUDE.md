# Project Rules: Smart Flashcard Vocabulary Trainer

## Language
- Everything in English: code, identifiers, comments, UI texts, README, commit messages.
- Existing German code is renamed in its own milestone (M2), never mixed with logic changes.

## Architecture (strict)
- **`src/Engine/`:** Pure business logic (Leitner boxes, Level Mode, unlocking, progress math). No console output, no file access.
- **`src/Storage/`:** All file access (`data/`, `progress/`).
- **`src/Presentation/`:** User interface only. Uses Engine and Storage through defined interfaces.
- Engine and Storage build the `trainer_core` library (linked by the app and all tests). Presentation is only part of the app.

## Content (word lists)
- Only our own word lists. Never use, copy or derive content from official lists (Instituto Cervantes, Goethe, Cambridge, DELE, DELF, …).
- Feature name: **Level Mode (CEFR A1–C2)**. Never name it after an official exam.
- German master list first, then translations. All languages share the same term IDs (e.g. `food_0012`).
- Layout: `data/<lang>/<level>/<NN_topic>.tsv`. Level and chapter come from the path.
- Columns (tab-separated): `id`, `word`, `hint`, `example_sentence`. Multiple valid answers in `word` are separated by ` | `. Hints are written in German (the learner's language).
- `data/` is licensed CC BY 4.0, code is MIT. `progress/` is gitignored.
- Once `tools/validate_data.py` exists, it must pass before every content commit.

## Workflow
- After every completed milestone (build and tests green): push `valkyrie/level-mode` and `valkyrie-refactor` to origin (github.com). No `--force`, never push or change `main`.
- Tags, pull requests and merges only after an explicit go.
- After v0.1: code changes only for bugs found while testing, each as its own `fix:` commit.
