# Quickstart: MG-3380

1. Build `mg_core_tests` (Release, -j 5, build token) on top of MG-3375.
2. `ctest -N -R "<regex from plan.md>"`, then the regex through the test token.
3. Expected: `non_chord_class_check: OK`; each planted fault (a patch file, tasks.md) makes it fail.
