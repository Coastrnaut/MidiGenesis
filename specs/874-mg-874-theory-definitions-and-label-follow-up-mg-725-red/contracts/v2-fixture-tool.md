# Contract: version 2 fixture tool actions (MG-874)

- `python -I scripts/experiments/validity.py theory write-v2` (authoring): writes tests/r6/theory/fixtures-v2/** from
  version 1 (read only) and the new-passage tables; prints `wrote N files`.
- `python -I scripts/experiments/validity.py theory check-v2 [--self-test]` (CTest `governance.r6_theory_definitions_v2`):
  exit 0 and `theory definitions v2: OK (<v2 sha256>)`, or `FAIL ...` lines, `theory definitions v2: FAIL (n)` and exit 1.
- C++ `r6_theory_fixtures_v2_load_check <fixtures-v2 dir>` (CTest `core.r6_theory_fixtures_v2_load`): prints
  `r6_theory_fixtures_v2_load_check: OK notes=<n> labels=<n>` or `FAIL` lines.
