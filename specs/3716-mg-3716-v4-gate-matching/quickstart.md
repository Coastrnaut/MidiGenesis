# Quickstart: MG-3716

1. Build: `cmake --build --preset agent-ninja-release --target midigenesis mg_core_tests` (through the build token).
2. Test: `ctest --preset agent-ninja-release -R "^analysis\.fault_"` (gate_matching plus the MG-3715 cases).
3. Fixture check by hand: `midigenesis target check tests/fixtures/target/gate-matching/v1.mgchart
   tests/fixtures/target/gate-matching/add.mgchart --rules <locked rnb rules> --genre funk --dialect funk` shows no
   note_count or onset_shift reason; with `thin.mgchart` note_count fails on `09 Synth bass` section 1 (28 -> 20).
4. Scores unchanged: rescore the 165 v1 parents with the locked rules and compare CHART and graded with the lock's
   v1-check-songs.json.
