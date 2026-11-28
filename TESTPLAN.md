# Test Plan (manual tests)

Automated tests run with `ctest --test-dir build --output-on-failure`.
This file collects the checks that need a human.

## M0 – Project skeleton
- [ ] Open the project in CLion and reload CMake: no errors, CMake 3.20+ accepted.
- [ ] Start `Vokabel_Trainer`: main menu appears, all menu items behave as before.
- [ ] In CLion, `test_harness` shows up as a CTest target and passes.
