# Quickstart: validate MG-753

Prerequisites: MG-728 and MG-736 reported done and merged to main; this branch merged main; contracts re-read.

1. Configure and build (Git Bash, below-normal, 8 jobs; no Debug):
   `cmake --preset windows-msvc` then
   `cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'`
   (the core-release build runs in the lead's gate, rule B6).
2. Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_chord_labeller)"`
   -> `Total Tests: 3`.
3. Run: `R6RX='^^(core\.r6_theory_cadence_checker^|core\.r6_theory_cadence_modes^|core\.r6_theory_chord_labeller)'`
   `cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'`;
   expected: 3/3 pass, each printing `<program>: OK`; the checker test prints the counts (31/31 chord map, 31/31
   realised with the construction key, notes_only key matches n/31 with the mismatch list).
4. Core-only tests: run by the lead's batch gate (rule B6), not in the slot.
5. Oracle agreement (evidence only, B5): for each dev cadence passage run
   `python -I scripts/experiments/theory_reference/theory_reference.py check <passage>.notes.json` into
   .autonomy/evidence/MG-753/reference/<passage>.json, then
   `build/windows-msvc/Release/mg_core_tests.exe cadence_checker_check tests/r6/theory/fixtures/dev --compare-reference .autonomy/evidence/MG-753/reference`
   -> prints `reference agreement: k/31 (oracle n/a: m)`. Never open the reference source.
