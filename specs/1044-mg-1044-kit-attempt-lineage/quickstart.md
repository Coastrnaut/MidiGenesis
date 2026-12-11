# Quickstart: MG-1044

1. `kit verify --run-dir tests/evidence/kit/records/verify/clean` passes; the `tampered`, `missing` and `unlisted`
   copies each fail naming the path.
2. `kit fidelity` on `tests/evidence/kit/records/s8/` with `resources/kit/fidelity-rules-dev.json` gives the verdicts
   in `expected.json` (ten rev10 rows).
3. `kit sanitize` on `records/sanitize/planted` then search the view for the planted key, path and host: none found.
4. Tests: `ctest --preset agent-ninja-release -R "^evidence\.r8_kit_rec_"` through the test token.
