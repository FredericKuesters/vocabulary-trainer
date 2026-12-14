# Test Plan (manual tests)

Automated tests run with `ctest --test-dir build --output-on-failure`.
This file collects the checks that need a human.

## v0.1 – complete test run
Use a test folder so your real progress stays untouched: `mkdir -p /tmp/vt && cp -r data /tmp/vt/`.

1. **Start**
   - [ ] `cmake -S . -B build && cmake --build build && ctest --test-dir build` – all tests pass.
   - [ ] `./build/vocabulary_trainer /tmp/vt` – main menu shows `Language: Spanish (ES)   Direction: ES -> DE` and `Level Mode: 0 % (A1 0 %)`.
2. **Learn a chapter**
   - [ ] Level Mode → A1 → chapter 1 *Greetings* → *Learn a round*: 17 words are asked, the Spanish example appears before, the German one after the answer.
   - [ ] `?` shows a hint that does not contain the answer.
3. **Unlocking**
   - [ ] Answer every word of chapter 1 correctly once (two rounds; use *Learn one box* → 0 for the rest): "*** Chapter 02 People (A1) unlocked! ***" appears and chapter 2 can be opened.
   - [ ] Choose a still locked chapter: a hint, nothing opens.
4. **Percentages**
   - [ ] The chapter line, the A1 line and the main menu show increasing percentages (sum of boxes / (words × 6)).
   - [ ] *Switch direction* → DE -> ES: everything starts again at 0 % and only chapter 1 is unlocked.
5. **Progress after restart**
   - [ ] Quit (`q`) and start again with `/tmp/vt`: percentages and unlocked chapters are unchanged in both directions.
   - [ ] `/tmp/vt/progress/` contains `es_de.tsv`, `es_de_unlock.tsv` (and the DE -> ES files if used); `/tmp/vt/data/` is unchanged.
6. **My Words (short check)**
   - [ ] Add a word, learn it, restart: it is still there with its box.

## Known issues
KI-1, KI-2 and KI-3 were fixed after M2, each in its own `fix:` commit with a regression test.
- ✅ **Fixed** – **KI-1 – Adding a word loses the first input:** Main menu option 1 reads the rest of the menu input line as the foreign word. The word stays empty and all fields shift (input `new / New / hint / sentence` is saved as `#new#New#1#hint`).
- ✅ **Fixed** – **KI-2 – Endless loop on non-numeric menu input:** Typing letters where a number is expected leaves `std::cin` in a failed state; the menu repeats forever and the program must be killed.
- ✅ **Fixed** – **KI-3 – End of input during a quiz or an edit changes data:** If the input ends (Ctrl+D) while a word is being asked, the empty answer counts as wrong and the word falls back to box 1. If it ends while a field is being edited, the field is emptied and saved. Existed before; not part of KI-1/KI-2.

## M0 – Project skeleton
*(Historical – these steps refer to the old menus, replaced in M3b.)*
- [ ] Open the project in CLion and reload CMake: no errors, CMake 3.20+ accepted.
- [ ] Start `vocabulary_trainer`: main menu appears, all menu items behave as before.
- [ ] In CLion, `test_harness` shows up as a CTest target and passes.

## M1 – Engine / Storage / Presentation split
*(Historical – these steps refer to the old menus, replaced in M3b.)*
Behaviour must be identical to before (except the removed AI generator menu item; "Quit" is now 5).
- [ ] Start with an existing `Spanish.txt` next to the binary: number of loaded words is shown.
- [ ] Learn a box (option 2): hint with `?`, correct answer moves the word up, wrong answer back to box 1, file is saved.
- [ ] Search (option 3 → 1) and browse (option 3 → 2, `n`/`p`/`q`), edit a field, return to the list and to the main menu.
- [ ] Switch language (option 4) and create a new language: a new empty `.txt` file appears.

## M2 – English renaming
*(Historical – these steps refer to the old menus, replaced in M3b.)*
- [ ] All menus, prompts and messages are English; no German UI text left.
- [ ] Default file is `Spanish.txt` (rename an old `Spanisch.txt` if you still have one).
- [ ] Browsing uses `n` (next), `p` (previous), `q` (quit).
- [ ] In CLion the targets are `vocabulary_trainer`, `test_harness`, `test_leitner`, `test_legacy_card_file`, `test_console_input`.

## Fix KI-1 – adding a word
*(Historical – these steps refer to the old menus, replaced in M3b.)*
- [ ] Main menu `1`, then enter `perro`, `der Hund`, `masculine`, `El perro duerme.`: the word list (option 3 → 2) shows `perro # der Hund`, all fields in the right place.

## Fix KI-2 – invalid menu input
*(Historical – these steps refer to the old menus, replaced in M3b.)*
- [ ] In every menu (main, learn box, edit entry, find mode, language, match number) type `abc`: an error appears and the program asks again; a valid number then works.
- [ ] `3abc`, an empty line and `-1` are rejected the same way.
- [ ] Press Ctrl+D in the main menu: the program says goodbye and exits (no endless loop).
- [ ] Browse (option 3 → 2): `n`, `p`, `q` and numbers still work; Ctrl+D returns to the main menu and quits.

## Fix KI-3 – end of input during quiz, edit or add
*(Historical – these steps refer to the old menus, replaced in M3b.)*
- [ ] Learn a box with at least two words, answer the first, then press Ctrl+D: "Quiz cancelled" appears; the first word moved, the second keeps its box.
- [ ] Edit a word (option 3), choose a field, press Ctrl+D instead of typing: "Editing cancelled", the word is unchanged in the file.
- [ ] Add a word (option 1), enter two fields, press Ctrl+D: "word not added", the file is unchanged.

## M3a – Engine and storage for the new format
No visible change in the program yet (the new modules are used by the UI in M3b).
- [ ] The program starts and behaves exactly as after the KI-3 fix.
- [ ] All tests pass in CLion, including `test_answer_check`, `test_progress`, `test_my_words_and_study_items`, `test_tsv_file`, `test_word_list_files`, `test_user_files`.

## M3b – My Words and new main menu
*(Menu numbers changed in M3c: "Quit" is now 4; the My Words file is now `user/my_words_es_de.tsv`.)*
Start with `./build/vocabulary_trainer` (or pass a test folder as argument to keep your real data untouched).
- [ ] Main menu shows language, direction and the items My Words / Switch direction / Quit; option 2 toggles ES -> DE and DE -> ES.
- [ ] My Words → Add word: enter Spanish word, German word, hint and two optional examples. An empty word or a tab is rejected; `user/my_words_es.tsv` appears.
- [ ] Learn box 0 in ES -> DE: the Spanish example is shown before, the German example after answering; `?` shows the hint; `Hund` is accepted for `der Hund`, `Maedchen` for `Mädchen`.
- [ ] Switch to DE -> ES: `perro` (without article) is wrong, `el cafe` for `el café` gives "Almost - check the accents" and counts as wrong.
- [ ] The percentages per direction change only for the direction you learned; `progress/es_de.tsv` and `progress/de_es.tsv` are separate.
- [ ] Edit word: search, pick a number, change a field; the change is in the file. Ctrl+D while typing a field cancels without saving.
- [ ] Delete word: answer `n` → nothing deleted; answer `y` → word and its progress in both files are gone.
- [ ] Break the header of `user/my_words_es.tsv` by hand: My Words shows an error and the file stays unchanged.
- [ ] Restart the program: words and percentages are still there; new IDs continue (custom_0002, ...).

## M3c – Language profiles
- [ ] Main menu shows `Language: Spanish (ES)` and items My Words / Switch direction / Switch language / Quit.
- [ ] "Switch language" with only Spanish says "Only one target language is available (Spanish)".
- [ ] Copy `tests/fixtures/data/xx/language.tsv` to `<test folder>/data/xx/` (plus `data/de` and `data/es` profiles), start the program with that folder: "Switch language" now offers Testish; My Words uses `user/my_words_xx_de.tsv`.
- [ ] Spanish behaves as before: `Hund` for `der Hund` correct, `perro` without article wrong, `el cafe` almost.
- [ ] Break `data/es/language.tsv` (e.g. remove the `name` line) in a test folder: the program prints a warning/error and does not offer Spanish.
- [ ] Remove `data/de/language.tsv` in a test folder: the program stops with "Native language profile cannot be loaded".

## M4 – German master list A1 and data validator
- [ ] `python3 tools/validate_data.py` prints `de: 600 words in 24 chapters`, `0 errors`, and lists the 5 intended meaning splits (sie/Sie, sein, morgen, spielen, der Fisch).
- [ ] Spot check 2–3 chapters in `data/de/A1/`: words fit A1, hints do not reveal the answer, example sentences are simple and correct German.
- [ ] Break a file on purpose in a copy (e.g. put the answer word into a hint, duplicate an ID): the validator reports it with file and line and exits with code 1.

## Context column and collisions (before M5)
- [ ] `python3 tools/validate_data.py` lists 5 "meaning pair" notes with their contexts and 0 errors.
- [ ] My Words: add `el tiempo – das Wetter` and `el tiempo – die Zeit`, learn ES -> DE box 0, answer `Zeit` for both: both correct, the output says "This card: das Wetter (also accepted: die Zeit)".
- [ ] In a test copy, give `sein` (basic_verbs_0002) the same context as basic_verbs_0001: the validator reports "needs different contexts".

## M5 – Spanish translation A1
- [ ] `python3 tools/validate_data.py`: `de: 602` and `es: 602` words, 0 errors, 0 warnings, 7 meaning pairs and 9 collisions (el tiempo, querer, ir, no, el número, la dirección, la mañana, la noche, buenas noches).
- [ ] Spot check 2–3 Spanish chapters in `data/es/A1/`: translations, accents, articles, example sentences; hints do not reveal the Spanish word.
- [ ] Latin American variants are accepted as alternatives (e.g. `el carro`, `la papa`, `el celular`) – visible once Level Mode exists (M7).

## M6 – Level Mode engine
No visible change in the program yet (the Level Mode menu comes in M7).
- [ ] All tests pass, including `test_level_progress` and `test_level_storage`.
- [ ] `python3 tools/validate_data.py tests/fixtures/chain/data`: 0 errors (warnings for the two intentionally untranslated test entries).

## M7 – Level Mode menu
- [ ] Main menu: `Level Mode: 0 % (A1 0 %) | My Words: …`, items 1 Level Mode … 4 Switch language (quit with `q`).
- [ ] Level Mode → A1: chapter 1 "Greetings" open, chapters 2–24 `[locked]`; choosing a locked chapter shows a hint.
- [ ] Chapter menu has exactly two options: *Learn a round (17 words, lowest boxes first)* and *Learn one box (0-6)*.
- [ ] After learning every word of chapter 1 correctly once: "*** Chapter 02 People (A1) unlocked! ***".
- [ ] DE -> ES: questions show the context, e.g. "sein (vorübergehend)"; Latin American variants are accepted (`el carro`, `la papa`).
- [ ] Collision: ES -> DE "el tiempo" accepts "Zeit" and "Wetter".
- [ ] Switch direction: the other direction starts again at chapter 1, with its own percentages.
- [ ] Restart: unlocked chapters and percentages are still there; `data/` is unchanged (`git status`).

## Menu navigation M1 – shortcut module
No visible change in the program yet (menus use the shortcuts from M2 on).
- [ ] All tests pass, including `test_navigation`.

## Menu navigation M2 – main menu and Level Mode
Use a test folder: `mkdir -p /tmp/vt && cp -r data /tmp/vt/`, start with `./build/vocabulary_trainer /tmp/vt`.
- [ ] Main menu, level list, chapter list and chapter menu end with `[q] Quit  [m] Main menu  [l] Level  [c] Chapter`.
- [ ] Chapter menu → `q`: the program ends at once ("Goodbye!").
- [ ] Chapter menu → `m`: main menu directly (no 0 0 0).
- [ ] Chapter menu → `l`: chapter list of A1; `0` there goes back to the level list.
- [ ] Fresh start → `c` in the main menu: chapter 01 Greetings opens; `l`: chapter list of A1.
- [ ] Open a chapter, `m`, then `c`: the same chapter opens again.
- [ ] Learn a round, then `q` right away; restart: the percentages of the round are there.
- [ ] Upper case (`Q`, `M`) works; `x` or `qq` shows an error and asks again.
- [ ] My Words still works with its numbers (shortcuts there come in M3).

## Menu navigation M3 – My Words, language switch, box prompt
- [ ] My Words menu: `0. Back` (no longer 5) and the jump bar; `m` → main menu, `q` → program ends.
- [ ] *Learn* in My Words and *Learn one box* in Level Mode: the box question shows the jump bar; `m` jumps, `9` shows an error.
- [ ] Edit/Delete with more than 20 own words: `>` next page, `<` previous page, `0` back to My Words; `n` is an error now.
- [ ] Edit menu: `0. Back` (no longer 6) and the jump bar; `q` ends the program, an edited field is already saved.
- [ ] Forms: adding a word with the Spanish word `q` stores `q` (no jump); searching `m` searches for "m".
- [ ] Delete question: only `y`/`n`; `q` asks again.
- [ ] My Words → `c`: Level Mode opens at the remembered or highest unlocked chapter.
- [ ] Switch language (needs a second language folder, otherwise only an info): jump bar shown, `0` cancels, `m` back to the main menu.

## Menu navigation M4 – jumps in the quiz
- [ ] A round starts with the line `[/q] Quit  [/m] Main menu  [/l] Level  [/c] Chapter`.
- [ ] Answer two words, then `/m`: "Round stopped. The current word was not graded.", the result shows 2 answers, then the main menu.
- [ ] Restart: the two answered words kept their new boxes, the word asked at `/m` did not change.
- [ ] `/c` goes back to the chapter menu, `/l` to the chapter list, `/q` ends the program; upper case works (`/M`).
- [ ] A plain `q` in the quiz is an answer (graded as wrong), not a jump.
- [ ] My Words → Learn: `/q` ends the program; the answered words are saved.

## Menu navigation fix – no quit number in the main menu
- [ ] Main menu lists only 1 Level Mode … 4 Switch language, then the jump bar (no `5. Quit`).
- [ ] `5` in the main menu: "[Error] Invalid choice! Please try again." and the main menu again.
- [ ] `q` (and `Q`) in the main menu ends the program; `Ctrl+D` too.

## A2 content M1 – validator: numbers continue across levels
- [ ] `python3 tools/validate_data.py`: 0 errors on the real data.
- [ ] Try it: copy `data/` to a test folder, add `data/de/A2/01_family.tsv` with the id `family_0010` (A1 goes up to `family_0025`); the validator reports "must be higher than family_0025 in A1".

## A2 content M3 – German master A2, chapters 01–12
The program shows A2 chapters only once they are translated (M5/M6); these checks are on the files.
- [ ] `python3 tools/validate_data.py`: 0 errors; the warning lists the untranslated A2 IDs.
- [ ] DE -> ES in Level Mode, A1 chapter 02 People: the questions show "der Freund (Freundschaft)" and "die Freundin (Freundschaft)".
- [ ] A1 chapter 16 Directions: the hint of "la esquina" talks about the street corner.
- [ ] Spot checks in `data/de/A2/`: no hint gives away the answer or a part of it, the example sentences are correct German at A2 level.

## A2 content M4 – German master A2, chapters 13–24
- [ ] `python3 tools/validate_data.py`: 0 errors; notes list the meaning pairs bringen, finden, leihen, die Decke, das Schloss.
- [ ] Spot checks in `data/de/A2/13_…` to `24_…`: hints give away neither the answer nor a part of it; example sentences are correct German at A2 level.
- [ ] `24_connectors.tsv`: every example sentence uses the word as a connector (word order after deshalb, trotzdem, obwohl …).

## A2 content M5 – Spanish A2, chapters 01–12
Test folder with A2 unlocked: `mkdir -p /tmp/vt/progress && cp -r data /tmp/vt/` and `printf 'key\tvalue\nlevel\tA2\ntopic\tfamily\n' > /tmp/vt/progress/es_de_unlock.tsv`.
- [ ] Level Mode shows A2 with 12 chapters; chapters 01 and 02 are open.
- [ ] ES -> DE, chapter 01: "el novio" accepts "Freund"; DE -> ES: "der Freund (Partner)" accepts "el novio", "der Freund (Freundschaft)" (A1) accepts "el amigo".
- [ ] Latin American variants are accepted, e.g. `extrañar`, `las papas fritas`, `la cobija`.
- [ ] Collisions accept every fitting answer, e.g. ES -> DE "esperar": "hoffen" and "warten".
- [ ] DE -> ES "finden (Meinung)" accepts "parecer", "creer" and "opinar".

## A2 content M6 – Spanish A2, chapters 13–24
Test folder with A2 unlocked, as in M5 (`topic` = `connectors` unlocks all A2 chapters).
- [ ] `python3 tools/validate_data.py`: 0 errors, 0 warnings (no untranslated IDs left).
- [ ] Level Mode shows A2 with 24 chapters of about 30 words; the main menu shows the A2 percentage.
- [ ] DE -> ES: "die Nachricht" → "el mensaje", "die Nachrichten" → "las noticias"; "leihen (jemandem geben)" → "prestar", "leihen (von jemandem bekommen)" → "pedir prestado"; "das Schloss (Gebäude)" → "el castillo".
- [ ] Latin American variants are accepted, e.g. `la alberca`, `el carro eléctrico`, `la banqueta`.
- [ ] Collisions accept every fitting answer, e.g. ES -> DE "perder": "verlieren" and "verpassen"; "el sello": "Briefmarke" and "Stempel".
- [ ] Chapter 24 Connectors: hints give grammar notes only (e.g. "danach Subjuntivo"), never the Spanish word.
- [ ] Spot checks in `data/es/A2/13_…` to `24_…`: no hint gives away the answer or a part of it.

## Gap texts M1 – gap marks in example sentences
No visible change yet (the data has no gaps; the quiz comes in M4/M5).
- [ ] All tests pass, including `test_gap_text` and the validator tests for gaps.
- [ ] `python3 tools/validate_data.py`: 0 errors; one warning "1329 example sentences without a gap".
- [ ] Try it in a test folder (`cp -r data /tmp/vt/`): mark `{Soy}` in `es/A1` (ser), start `./build/vocabulary_trainer /tmp/vt`: the quiz shows "Soy profesora." without braces.
- [ ] In the test folder, `{Soy profesora.` or `{Soy} {profesora}.` makes the validator report an error; braces in a German sentence too.

## Gap texts M2 – gaps in Spanish A1
- [ ] `python3 tools/validate_data.py`: 0 errors; the warning now lists 727 sentences without a gap (only A2 left).
- [ ] Spot checks in `data/es/A1/`: every sentence has one gap around the asked word, in the form used in the sentence (`{Soy} profesora.`, `Me {levanto} a las siete.`, `Los {zapatos} son nuevos.`); the article stays outside.
- [ ] Alternatives in a gap fit the sentence: `Mi {coche | carro} es rojo.`, `{Tomo | Cojo} el autobús de las ocho.`
- [ ] Rewritten: `basic_verbs_0024` "Por favor, {contesta | responde} pronto." (was "Por favor, contéstame pronto.").
- [ ] Level Mode A1, ES -> DE and DE -> ES: the example sentences appear without braces.

## Gap texts M3 – gaps in Spanish A2, missing gap is an error
- [ ] `python3 tools/validate_data.py`: 0 errors, 0 warnings.
- [ ] In a test folder, remove the braces of one Spanish sentence: the validator reports "has 0 gaps, word lists need exactly one" and exits with code 1.
- [ ] Spot checks in `data/es/A2/`: one gap per sentence, pronouns outside (`Me {alegro} mucho de tu visita.`), alternatives fit the sentence (`Estas setas son {tóxicas | venenosas}.`).
- [ ] Rewritten sentences (see the M3 report): e.g. `relationships_0019` "{Echo de menos | Extraño} mucho a mi familia.", `transport_0054` "Me {abrocho el cinturón | pongo el cinturón} antes de salir."
- [ ] Level Mode A2: the example sentences appear without braces.

## Gap texts M3b – extra gap sentences
- [ ] `python3 tools/validate_data.py`: 0 errors, 0 warnings; a note "es: 7 extra gap sentences in gaps/".
- [ ] Main sentences have their imperative back, the whole word in the gap: `{Tráeme} un vaso de agua, por favor.`, `{Siéntese}, por favor.`, `Por favor, {contéstame | respóndeme} pronto.`
- [ ] `data/es/A1/gaps/03_basic_verbs.tsv` and `data/es/A2/gaps/*.tsv` hold the rewritten sentences (`¿Me {traes} un vaso de agua, por favor?` …).
- [ ] Attached pronouns: `¿Puede {repetirlo}, por favor?`, `Quiero {quejarme} del servicio.`
- [ ] Level Mode: the vocabulary quiz shows only the main sentence (e.g. "Tráeme un vaso de agua, por favor."), without braces; the program starts without errors.
- [ ] In a test folder: a row in `gaps/` with an unknown id, two gaps or the main sentence again makes the validator fail.

## Gap texts M4 – gap quiz engine
No visible change yet (the menu comes in M5).
- [ ] All tests pass, including `test_gap_quiz` (it also builds a gap item for all 1329 Spanish words: new words get 4 choices, 7 words have extra sentences).
- [ ] `python3 tools/validate_data.py`: 0 errors, 0 warnings.

## Gap texts M5 – gap text round
Use a test folder: `mkdir -p /tmp/vt && cp -r data /tmp/vt/`, start with `./build/vocabulary_trainer /tmp/vt`.
- [ ] Chapter menu shows `Gap texts: 0 %` and `3. Gap text round (17 sentences, choose or type the missing word)`.
- [ ] A new chapter: every question shows `Sentence: … ___ …`, `Word: …` (with the meaning note, e.g. `sein (dauerhaft)`) and 4 numbered words; exactly one fits.
- [ ] After an article before the gap (`Una ___`, `Los ___`) the other words have the same gender and number.
- [ ] `?` shows the hint; `0`, `5` or a typed word in a choice give "Please type a number from 1 to 4." and ask again.
- [ ] After each answer: "Correct!" or "Wrong. Correct answer: …", then the full sentence.
- [ ] After the round: "You knew x of y gaps." and `Gap texts 01 Greetings: 0 % -> …`; `/tmp/vt/progress/es_gap.tsv` exists, `es_de.tsv` is not changed by gap rounds; no chapter is unlocked by gap texts.
- [ ] A word answered correctly twice (box 2) is asked by typing: `Your answer (Spanish)`; `traeme` for `Tráeme` gives "Almost - check the accents" (counts as wrong).
- [ ] A2 05 Basic verbs: "Tráeme un vaso de agua" and "¿Me traes un vaso de agua?" both appear over several rounds (sentence pool).
- [ ] `/m` during the round: "Round stopped. The current sentence was not graded.", the answered gaps are saved; `/c`, `/l`, `/q` work as in the word quiz.
- [ ] Switch direction (DE -> ES): the gap boxes are the same (one gap file per target language).
- [ ] A broken `progress/es_gap.tsv` (e.g. one line `broken`): Level Mode reports the invalid file and does not overwrite it.

## Grammar packs G-M1 – data format and sample pack
No visible change in the program yet (the menu comes in G-M3).
- [ ] All tests pass, including `test_grammar_files` and the validator tests for grammar packs.
- [ ] `python3 tools/validate_data.py`: 0 errors, 0 warnings; note "es: 1 grammar packs with 14 exercises".
- [ ] Read `data/es/A1/grammar/02_ser_estar/`: rule, typical mistake, 4 examples, 4 recognize, 4 complete and 2 apply exercises are correct Spanish and correct German.
- [ ] In a test folder: a pack with a wrong chapter, order 7, a recognize answer missing in the choices or only 2 examples makes the validator fail.

## Grammar packs G-M2 – engine
No visible change in the program yet (the menu comes in G-M3).
- [ ] All tests pass, including `test_grammar_quiz` (unlocking, rounds, the three checks, loading `progress/es_grammar.tsv`).
- [ ] Level Mode still opens normally with the real data; a broken `progress/de_es.tsv` while learning ES -> DE only gives a warning.

## Grammar packs G-M3 – menu and exercises
Test folder with A1 02 People unlocked and its words out of box 1, so pack 2 (ser und estar) is free:
`mkdir -p /tmp/vt/progress && cp -r data /tmp/vt/`, then
`printf 'key\tvalue\nlevel\tA1\ntopic\tpeople\n' > /tmp/vt/progress/es_de_unlock.tsv` and
`(printf 'id\tbox\n'; tail -n +2 data/es/A1/02_people.tsv | cut -f1 | sed 's/$/\t2/') > /tmp/vt/progress/es_de.tsv`.
- [ ] Chapter menu of A1 02 People: `4. Grammar (1 pack)`; other chapters: `4. Grammar (no packs yet)`, choosing it gives an info.
- [ ] Pack list shows `1. ser und estar   0 %`; with fresh progress (no `es_de.tsv`) it shows `[locked: every word out of box 1]` and choosing it explains the lock.
- [ ] Opening the pack shows the rule, 4 examples with translation and the typical mistake (Wrong/Right).
- [ ] *Practise*: recognize first (numbers only, `?` shows the rule), then complete (with the help in brackets), then translate; after each answer "Correct!/Wrong." and the full sentence.
- [ ] Translate: `donde esta el hotel` gives "Almost - check the accents"; `¿Dónde está el hotel?` and `dónde está el hotel` are correct.
- [ ] After the round: "You solved x of y exercises." and the pack percentage; `/tmp/vt/progress/es_grammar.tsv` exists; word percentages are unchanged.
- [ ] `/m` in a grammar round goes straight to the main menu, `/c` back to the chapter menu; answered exercises are saved.
- [ ] A word round that moves every word of a chapter out of box 0/1 shows `*** Grammar pack "…" unlocked! ***` (needs a chapter with a pack of that number).
- [ ] Switch direction (DE -> ES): the pack stays unlocked and keeps its percentage.

## Grammar packs G-R1–G-R3 – revision (forms, unlocking by words, feedback)
Test folder where ser/estar is free (it appears in A1 11 Home):
`mkdir -p /tmp/vt/progress && cp -r data /tmp/vt/`, then
`printf 'key\tvalue\nlevel\tA1\ntopic\thome\n' > /tmp/vt/progress/es_de_unlock.tsv` and
`(printf 'id\tbox\n'; cat data/es/A1/*.tsv | grep -v '^id' | cut -f1 | sed 's/$/\t1/') > /tmp/vt/progress/es_de.tsv`.
- [ ] `python3 tools/validate_data.py`: 0 errors; note "grammar pack A1/02_ser_estar appears in A1 11_home".
- [ ] A1 11 Home: `4. Grammar (1 pack)`; the pack list shows `1. ser und estar   NEW`. Other chapters: `no packs yet`.
- [ ] Without the `es_de.tsv` above the pack shows `[locked: x of 24 words learned, 20 needed]`.
- [ ] Opening the pack: rule with the two exceptions (estar muerto, La fiesta es en mi casa), the table of forms, 5 examples with translation, the typical mistake.
- [ ] Practise: first up to 4 form tasks (`Form: ser - tú -> ?`), then recognize and complete with the German translation in brackets, then translate.
- [ ] `?` shows the rule and the table of forms.
- [ ] After every answer a line `-> …` with the reason (e.g. `Ort → estar: ellos → están`).
- [ ] Complete with a wrong form: `Gap 1: »son« -> sois`. Translate with a wrong word: `Your answer: mi madre »es« en la cocina` / `Correct: Mi madre »está« en la cocina.`
- [ ] After the round the pack shows a percentage instead of `NEW`; switching direction keeps it.
- [ ] Reward: with `es_de.tsv` where the ser/estar words are still in box 0, learn them in a word round to box 1; after the round a box `New grammar pack: ser und estar` names `A1 - 11 Home`.

## Grammar packs G-M4 block 1 – A1 packs 01–14
Test folder with A1 01–06 free and their words in box 1:
`mkdir -p /tmp/vt/progress && cp -r data /tmp/vt/`, then
`printf 'key\tvalue\nlevel\tA1\ntopic\tquestions\n' > /tmp/vt/progress/es_de_unlock.tsv` and
`(printf 'id\tbox\n'; cat data/es/A1/0[1-6]_*.tsv | grep -v '^id' | cut -f1 | sed 's/$/\t1/') > /tmp/vt/progress/es_de.tsv`.
- [ ] `python3 tools/validate_data.py`: 0 errors; the notes name the chapter of every pack (01 greetings … 06 questions).
- [ ] Every chapter A1 01–06 shows `4. Grammar (n packs)` with the packs of the list, all `NEW`.
- [ ] Each pack: the rule is short and correct, the table (if any) is right, examples and translations fit.
- [ ] Spot check the Spanish of every pack (also with a learner): natural sentences, correct accents (`¿Cómo está usted?`, `veintidós`, `por qué`).
- [ ] Practise each pack once: forms, recognize, complete and translate work; explanations make sense.

## Grammar packs – key words and G-M4 block 2 (A1 packs 15–23)
Test folder with all A1 words in box 1 and A1 11 unlocked:
`(printf 'id\tbox\n'; cat data/es/A1/*.tsv | grep -v '^id' | cut -f1 | sed 's/$/\t1/') > /tmp/vt/progress/es_de.tsv`,
`printf 'key\tvalue\nlevel\tA1\ntopic\thome\n' > /tmp/vt/progress/es_de_unlock.tsv`.
- [ ] `python3 tools/validate_data.py`: 0 errors; ser and tener appear in A1 03, porque, negation and age in A1 06, block 2 in A1 07–11.
- [ ] A pack whose key word is still in box 0 shows `[locked: …, key words not learned yet]`.
- [ ] A1 11 Home lists: hay, estar: Formen und Ort, hay oder estar, ser und estar (in this order).
- [ ] Uhrzeit: "Es ist halb drei" → las dos y media (the German "halb" trap is explained).
- [ ] Every recognize exercise with two grammatical choices (jueves/viernes, dos/tres) is decided by the translation.
- [ ] Spot check the Spanish and German of every pack of block 2.

## Grammar packs G-M4 block 3 (A1 packs 25–36)
Test folder as for block 2, but `topic` = `adjectives` in `es_de_unlock.tsv` (all A1 chapters free).
- [ ] `python3 tools/validate_data.py`: 0 errors; packs 25–36 appear in A1 12, 13, 14, 16, 17, 19, 21, 22, 24 as in the ROADMAP list; 36 packs with 436 exercises.
- [ ] A1 12 Daily routine lists: Reflexive Verben, Stammwechsel, poder + Infinitiv (in this order).
- [ ] Wrong choices that do not exist (dorme, costan, duermís, queres, puedemos, poden, azuls, grisa) are explained in the `->` line; also vivéis (19), veinte y dos and uno y treinta (08).
- [ ] Spot check the Spanish and German of every pack of block 3 (also with a learner).
