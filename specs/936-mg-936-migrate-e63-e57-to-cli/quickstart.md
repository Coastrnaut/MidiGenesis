# Quickstart: E63 and E57 migration (MG-936)

1. Build through the token (agent-ninja-release).
2. `mg_evidence entry describe --entry E63 --json` and `--entry E57`: compare with the constants census in the reports.
3. `ctest --preset agent-ninja-release -R "^(research\.r7_equiv_e63|research\.r6_e63|research\.r7_equiv_e57|research\.r6_e57)$" --timeout 900`.
4. Reports: docs/lab/engineering/rounds/round7/equivalence/e63.md and e57.md, every field identical.

## Analyze result (2026-12-07)

/speckit-analyze: 13/13 FR and 5/5 SC covered, 0 critical, 0 high; 1 medium fixed (T014 now pins the random-plan
candidates against the old `random_plan` sequence and the MODE_STEPS constant against corpus.py, FR-006/R5); 1 low fixed
(a stray prerequisite on MG-935 removed from tasks.md).
