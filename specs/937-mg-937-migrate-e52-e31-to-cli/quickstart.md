# Quickstart: E52 and E31 migration (MG-937)

1. Build through the token (agent-ninja-release).
2. `mg_evidence entry describe --entry E52 --json` and `--entry E31`: compare with the constants census in the reports.
3. `ctest --preset agent-ninja-release -R "^(research\.r7_equiv_e52|research\.r6_e52|research\.r7_equiv_e31|research\.r6_e31)$" --timeout 900`.
4. Reports: docs/lab/engineering/rounds/round7/equivalence/e52.md and e31.md, every field identical; the E52 call map
   (batch rows vs single calls) and the theory_reference sha256 listed.
