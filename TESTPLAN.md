# Test Plan (manual tests)

Automated tests run with `ctest --test-dir build --output-on-failure`.
This file collects the checks that need a human.

## Known issues
Fixed right after M2, each as its own `fix:` commit with a regression test.
- ✅ **Fixed** – **KI-1 – Adding a word loses the first input:** Main menu option 1 reads the rest of the menu input line as the foreign word. The word stays empty and all fields shift (input `new / New / hint / sentence` is saved as `#new#New#1#hint`).
- **KI-2 – Endless loop on non-numeric menu input:** Typing letters where a number is expected leaves `std::cin` in a failed state; the menu repeats forever and the program must be killed.

## M0 – Project skeleton
- [ ] Open the project in CLion and reload CMake: no errors, CMake 3.20+ accepted.
- [ ] Start `vocabulary_trainer`: main menu appears, all menu items behave as before.
- [ ] In CLion, `test_harness` shows up as a CTest target and passes.

## M1 – Engine / Storage / Presentation split
Behaviour must be identical to before (except the removed AI generator menu item; "Quit" is now 5).
- [ ] Start with an existing `Spanish.txt` next to the binary: number of loaded words is shown.
- [ ] Learn a box (option 2): hint with `?`, correct answer moves the word up, wrong answer back to box 1, file is saved.
- [ ] Search (option 3 → 1) and browse (option 3 → 2, `n`/`p`/`q`), edit a field, return to the list and to the main menu.
- [ ] Switch language (option 4) and create a new language: a new empty `.txt` file appears.

## M2 – English renaming
- [ ] All menus, prompts and messages are English; no German UI text left.
- [ ] Default file is `Spanish.txt` (rename an old `Spanisch.txt` if you still have one).
- [ ] Browsing uses `n` (next), `p` (previous), `q` (quit).
- [ ] In CLion the targets are `vocabulary_trainer`, `test_harness`, `test_leitner`, `test_legacy_card_file`, `test_console_input`.

## Fix KI-1 – adding a word
- [ ] Main menu `1`, then enter `perro`, `der Hund`, `masculine`, `El perro duerme.`: the word list (option 3 → 2) shows `perro # der Hund`, all fields in the right place.
