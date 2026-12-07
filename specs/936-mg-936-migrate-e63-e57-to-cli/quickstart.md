# Quickstart: E63 and E57 migration (MG-936)

1. Build through the token (agent-ninja-release).
2. `mg_evidence entry describe --entry E63 --json` and `--entry E57`: compare with the constants census in the reports.
3. `ctest --preset agent-ninja-release -R "^(research\.r7_equiv_e63|research\.r6_e63|research\.r7_equiv_e57|research\.r6_e57)$" --timeout 900`.
4. Reports: docs/lab/engineering/rounds/round7/equivalence/e63.md and e57.md, every field identical.
