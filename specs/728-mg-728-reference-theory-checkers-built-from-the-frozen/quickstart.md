# Quickstart: MG-728

From the repository root (no build needed for the Python; the CTests need the Release preset configured):

1. `python -I scripts/experiments/theory_reference/theory_reference.py check tests/r6/theory/fixtures/dev/we-3a.notes.json`
   -> one parallel-fifths finding at tick 960, voices U and L.
2. `python -I scripts/experiments/theory_reference/test_theory_reference.py selftest` -> `theory reference selftest: OK`
3. `python -I scripts/experiments/theory_reference/test_theory_reference.py dev` -> per-rule counts, 0 mismatches,
   `theory reference: OK`
4. `python -I scripts/experiments/theory_reference/test_theory_reference.py frozen` -> `theory reference frozen: OK`
5. `ctest --preset windows-msvc-release -R "^(governance\.r6_theory_reference|governance\.r6_theory_reference_selftest|governance\.r6_theory_reference_frozen)"`
   -> 3 tests, all passed.

Contracts: [contracts/reference-cli.md](contracts/reference-cli.md); data: [data-model.md](data-model.md).
