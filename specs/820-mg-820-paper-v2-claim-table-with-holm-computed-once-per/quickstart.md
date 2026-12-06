# Quickstart: claim table

1. On a planted root (the tests build one with `tests/r6/paper/claims/claims_common.py`):
   `python -I scripts/experiments/evidence.py claims holm --root <planted> --out <planted>/out` then
   `python -I scripts/experiments/evidence.py claims table --root <planted> --out <planted>/out`.
   Expect exit 0, family-table.json, claim-table.json and claim-table.md in `<planted>/out`.
2. On the repository (before any registered run): `claims holm --out <scratch>` and `claims table --out <scratch>`
   give 80 reasons, all `untested`, round-level count 0 of 6. Never write the default folder before MG-826.
3. Named tests: `ctest --preset agent-ninja-release -R "^governance\.r6_(family_holm_once|claim_table_rules|claim_table_no_instrument_backing|claim_table_weights)$"`.
