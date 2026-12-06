# Quickstart: MG-882

From the slot root:

1. `python -I scripts/experiments/validity.py theory write-v2` (regenerates tests/r6/theory/fixtures-v2)
2. `python -I scripts/experiments/validity.py theory check-v2 --self-test` -> `theory definitions v2: OK (...)`
3. `python -I scripts/experiments/theory_reference/test_theory_reference.py dev` -> `v2: known label defects excluded 0`
   and `theory reference: OK`
4. `python -I scripts/experiments/theory_reference/test_theory_reference.py hashes` -> paste into the protocol's Frozen
   hashes block; then `frozen` -> `theory reference frozen: OK`
5. `cmake -DCLASS=pins -P cmake/goldens_update.cmake` on a clean tree
6. `ctest --preset windows-msvc-release -R "^(governance\.r6_theory_reference|governance\.r6_theory_reference_frozen|governance\.r6_theory_reference_selftest|governance\.r6_theory_definitions_v2|core\.r6_theory_fixtures_v2_load)$"`
