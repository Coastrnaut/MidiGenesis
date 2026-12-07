# Quickstart: validate the E17 migration (MG-932)

Prerequisites: MG-909, MG-907, MG-921, MG-902, MG-899 and the shared entry command with step mode.

1. `mg_evidence entry describe --entry E17 --json`: constants census.
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e17$" --timeout 900` (six pins, refusals, overrides,
   key presence, seam-table cross-check, equivalence).
3. `ctest --preset agent-ninja-release -R "^research\.r6_e17$"` (58 assertions on the oracle export).
4. By hand: `mg_evidence equiv run --entry E17 --old-rev <oracle> --inputs dev ...` with the SEEDS override on both
   sides; `mg_evidence equiv compare --class I` for R6-004 seam rows and note hashes only.
5. `freeze --check` OK.

Never `--bin-root`, never registered seeds, never out/r6-holdout or its backup.

## Evidence notes
(filled at implementation)
