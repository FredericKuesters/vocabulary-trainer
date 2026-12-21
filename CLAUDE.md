# Project Rules: Smart Flashcard Vocabulary Trainer

## Language
- Everything in English: code, identifiers, comments, UI texts, README, commit messages.

## Architecture (strict)
- **`src/Engine/`:** Pure business logic (Leitner boxes, Level Mode, unlocking, progress math). No console output, no file access.
- **`src/Storage/`:** All file access (`data/`, `progress/`).
- **`src/Presentation/`:** User interface only. Uses Engine and Storage through defined interfaces.
- Engine and Storage build the `trainer_core` library (linked by the app and all tests). Presentation is only part of the app.

## Languages
- Never wire a language into the code. Code speaks of **native** (language of the master lists, default `de`) and **target**; directions are `TargetToNative` / `NativeToTarget`.
- Everything language specific comes from `data/<code>/language.tsv` (`name`, `article`, `answer_article`, `spelling`, `accent`). Target languages = folders in `data/` with a profile, except the native one.
- File names use codes: `progress/<from>_<to>.tsv`, `user/my_words_<target>_<native>.tsv`.

## Content (word lists)
- Only our own word lists. Never use, copy or derive content from official lists (Instituto Cervantes, Goethe, Cambridge, DELE, DELF, …).
- Feature name: **Level Mode (CEFR A1–C2)**. Never name it after an official exam.
- German master list first, then translations. All languages share the same term IDs (e.g. `food_0012`).
- Layout: `data/<lang>/<level>/<NN_topic>.tsv`. Level and chapter come from the path.
- Columns (tab-separated, first line is the header): `id`, `word`, `context`, `hint`, `example_sentence`. Multiple valid answers in `word` are separated by ` | `. Hints are written in German (the learner's language). Empty files are not chapters.
- **Hint rule:** A hint must never reveal the answer. It contains neither the answer word nor any form of it (plural, article + word, word stem). Grammar notes such as "feminin" or "unregelmäßige Mehrzahl" are allowed. `tools/validate_data.py` checks at least that the hint does not contain the answer word (without article, ignoring case).
- **Gap marks (`example_sentence`, target languages only):** The asked word is marked in curly braces in the form used in the sentence, article outside: `{Soy} profesora.`, `La {amistad} dura.` Equivalent forms inside one gap are separated by ` | ` (main form first): `{Echo de menos | Extraño} a mi familia.` Word list sentences have exactly one contiguous gap; rewrite a sentence whose expression would be split. Separate pronouns stay outside the gap (`Me {levanto} a las siete.`); a pronoun attached to the word goes into the gap with the whole word (`{Tráeme} un vaso de agua.`, `¿Puede {repetirlo}?`). Other alternatives go into the gap only if they fit the sentence in the same form. Native sentences have no braces. The program shows sentences without braces. Extra gap sentences for a word: `data/<lang>/<level>/gaps/<NN_topic>.tsv` (columns `id`, `sentence`, several rows per ID, same gap rules, no sentence twice); the quiz picks one sentence of the word at random, progress stays per word, and the vocabulary quiz shows only `example_sentence`. The format (`src/Engine/GapText.h`) also allows a gap inside a word (`habl{amos}`) and several gaps per text, for the grammar packs. `tools/validate_data.py` checks it.
- **Grammar packs (target languages):** `data/<lang>/<level>/grammar/<NN_rule>/` with `pack.tsv` (`key`/`value`: `title`, `rule`, `mistake`, `correction`, optional `forms_header` such as `ser | estar`; texts in German), optional `forms.tsv` (`label`, `forms` with ` | `, one form per column, e.g. `tú` → `eres | estás`) and `exercises.tsv` (`id`, `stage`, `prompt`, `cue`, `choices`, `answer`, `translation`, `explanation`, `words`). IDs `<rule>_<NNNN>` (rule = folder name without `NN_`), never reused. Stages: `example` (target sentence, gaps mark the grammar point, `translation`; 3–5 per pack), `recognize` (one gap, `choices` with ` | `, the gap's answer among them), `complete` (one or more gaps, also inside a word: `habl{amos}`; optional `cue`), `apply` (native `prompt` without gaps, `answer` = target solutions with ` | `, word order variants as alternatives). `translation` is required except for `apply`, `explanation` (a short reason such as `tú → eres`) for every exercise, `words` (word list IDs used in the sentence, ` | `) for every row. Use natural sentences with any words; there is no chapter field: a pack appears in the first chapter of the chain from which 80 % of its words and all its `key_words` (optional in `pack.tsv`, the words the pack is about, e.g. ser) are introduced (the validator names it) and unlocks when 80 % of its words and all key words are in box 1 or higher (better direction per word); a practised pack stays unlocked. No sentence twice in a pack (also not as example and translation). If both choices of a recognize exercise are grammatical (dos/doce, no/sí), the translation must decide; if a wrong choice is a form that does not exist (vivéis, dorme), the explanation names the typical mistake. The level folder and `NN_` only group and order the packs. Own sentences only. `tools/validate_data.py` checks it.
- **Meaning pairs (native language):** If a native word has two translations with different meanings (sein → ser / estar), it gets two master entries with their own IDs. Each gets a short `context` (≤ 30 characters, no brackets, e.g. `dauerhaft` / `vorübergehend`) that is always shown with the question: "sein (dauerhaft)". `context` is empty for all other words and must not reveal the target answer. ` | ` is only for equivalent alternatives. New cases found while translating are listed to the user before the master list is changed.
- **Regional variants:** European Spanish is the main form; frequent Latin American variants are added as ` | ` alternatives after it (`el coche | el carro`, `el zumo | el jugo`).
- **Collisions (target languages):** If two IDs get the same target word (el tiempo = das Wetter / die Zeit), both entries keep that word without `context`; when asked, every answer of cards with the same question counts as correct and progress goes to the asked ID.
- **IDs:** `<topic>_<NNNN>` with the topic of the chapter file (`family_0001`), unique per language across all levels. A word appears only once per language, except meaning pairs (native, with context) and collisions (target).
- **IDs across levels:** Numbers continue per topic across all levels of a language (A2 `family` starts after the highest existing `family_` number, e.g. `family_0026`). A new entry gets the highest number of its topic + 1. Each topic appears at most once per level, so `level` + `topic` identifies a chapter (used by `progress/*_unlock.tsv`).
- **IDs are never reused:** Existing IDs never change. If a master entry is removed, its number stays unused, so existing progress in `progress/` never ends up on a different word (check the git history before picking a number). Prefer replacing a word's content over deleting the entry.
- Code is licensed PolyForm Noncommercial 1.0.0 (`LICENSE`), `data/` CC BY-NC 4.0 (`LICENSE-DATA`); never change the license texts. `progress/` and `user/` are gitignored.
- Progress per direction: `progress/<from>_<to>.tsv`, e.g. `es_de.tsv`, `de_es.tsv` (`id`, `box`). Boxes 0-6: new = 0; correct +1 (max 6); wrong → 1, but 0 stays 0. Percent = sum of boxes / (words × 6).
- **Level Mode unlocking:** One chain over all levels (A1 01 … A1 24, A2 01 …), per direction. Only the first chapter is unlocked at the start. Highest unlocked chapter = maximum of (k + lowest box in k) over all unlocked chapters k, repeated until stable, limited to the chain; it never decreases. Stored in `progress/<from>_<to>_unlock.tsv` (`key`/`value`: `level`, `topic`). If the stored chapter no longer exists, warn and recompute from the boxes.
- My Words: `user/my_words_<target>_<native>.tsv` with `id`, `<target>_word`, `<native>_word`, `hint`, `<target>_example`, `<native>_example`; IDs `custom_0001…`. Only this list is editable in the program; `data/` is read-only.
- Never overwrite a file that failed to load; report the error instead.
- The program reads `data/`, `user/` and `progress/` from the project folder (default: the source folder, or the first command line argument). Tests always use a temporary folder.
- Once `tools/validate_data.py` exists, it must pass before every content commit.

## Workflow
- New features on `valkyrie/<topic>` branches, one milestone per go.
- Push only after Frédéric's explicit approval. No `--force`, never push or change `main`.
- Tags, pull requests and merges only after an explicit go.
- Bugs found while testing: each as its own `fix:` commit.
