# Quickstart: MG-874

1. `python -I scripts/experiments/validity.py theory check-v2 --self-test` -> `theory definitions v2: OK (...)`.
2. Build Release, then `ctest --preset windows-msvc-release -R "^(governance\.r6_theory_definitions_frozen|governance\.r6_theory_fixtures_manifest|core\.r6_theory_fixtures_load|governance\.r6_theory_definitions_v2|core\.r6_theory_fixtures_v2_load)$"` -> 5 tests pass.
3. `git diff main -- docs/lab/engineering/rounds/round6/contracts/theory-definitions.md tests/r6/theory/fixtures` is empty.
