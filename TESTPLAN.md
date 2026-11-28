# Test Plan (manual tests)

Automated tests run with `ctest --test-dir build --output-on-failure`.
This file collects the checks that need a human.

## Known issues
Fixed right after M2, each as its own `fix:` commit with a regression test.
- **KI-1 – Adding a word loses the first input:** Main menu option 1 reads the rest of the menu input line as the foreign word. The word stays empty and all fields shift (input `neu / Neu / tipp / satz` is saved as `#neu#Neu#1#tipp`).
- **KI-2 – Endless loop on non-numeric menu input:** Typing letters where a number is expected leaves `std::cin` in a failed state; the menu repeats forever and the program must be killed.

## M0 – Project skeleton
- [ ] Open the project in CLion and reload CMake: no errors, CMake 3.20+ accepted.
- [ ] Start `vocabulary_trainer`: main menu appears, all menu items behave as before.
- [ ] In CLion, `test_harness` shows up as a CTest target and passes.

## M1 – Engine / Storage / Presentation split
Behaviour must be identical to before (except the removed "Datenbank Füllen lassen (KI)" item; "Beenden" is now 5).
- [ ] Start with an existing `Spanisch.txt` next to the binary: number of loaded words is shown.
- [ ] Learn a box (option 2): hint with `?`, correct answer moves the word up, wrong answer back to box 1, file is saved.
- [ ] Search (option 3 → 1) and browse (option 3 → 2, `w`/`z`/`a`), edit a field, return to the list and to the main menu.
- [ ] Switch language (option 4) and create a new language: a new empty `.txt` file appears.
