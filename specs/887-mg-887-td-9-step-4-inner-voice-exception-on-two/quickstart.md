# Quickstart: MG-887

1. `python -I scripts/experiments/validity.py theory write-v2` then `git status tests/r6/theory` shows only the two
   labels and manifest.json changed.
2. `python -I scripts/experiments/theory_reference/test_theory_reference.py dev` -> "theory reference: OK", v2 known
   label defects 0.
3. `python -I scripts/experiments/theory_reference/test_theory_reference.py hashes` -> paste into the protocol; then
   `... frozen` -> "theory reference frozen: OK".
4. `ctest --preset agent-ninja-release -R "^(governance\.r6_theory_reference|governance\.r6_theory_reference_frozen|governance\.r6_theory_reference_selftest|governance\.r6_theory_definitions_v2|core\.r6_theory_fixtures_v2_load)$"`.
