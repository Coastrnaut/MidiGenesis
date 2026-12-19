# Quickstart: MG-2040

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests` (through the build token).
2. Run: `ctest --preset agent-ninja-release -R "^adherence\.requested_vs_estimated_key$"`. Expected: the planted song
   (declared D minor, notes E major) fails the D minor key item; a song declared C major with D minor notes passes;
   a drum-only song declared D minor fails with "cannot be estimated".
3. Regression: `ctest --preset agent-ninja-release -R "key_not_estimable|brief_adherence|structure_adherence|unit\.analysis|r6_evaluate_adherence|r6_adherence_planted"`.
See [contracts/key-item.md](contracts/key-item.md).
