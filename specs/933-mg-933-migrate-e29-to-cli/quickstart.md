# Quickstart: validate the E29 migration (MG-933)

Prerequisites: MG-909, MG-907, MG-922, MG-899, MG-900, MG-902 and the shared entry command.

1. `mg_evidence entry describe --entry E29 --json`: constants census.
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e29$" --timeout 900` (three pins, refusals, overrides,
   key presence, trace cross-check, equivalence).
3. `ctest --preset agent-ninja-release -R "^research\.r6_e29$"` (old assertions on the oracle export).
4. By hand: `mg_evidence equiv run --entry E29 --old-rev <oracle> --inputs dev|synthetic --dev-bin` with the SONG_IDS
   override on both sides.
5. `freeze --check` OK.

Never `--bin-root`, never registered seeds or the R6-004 briefs as run inputs, never out/r6-holdout or its backup.

## Evidence notes
- 2026-12-07 /speckit-analyze: 12/12 FR and 5/5 SC covered by T001-T021; 0 critical, 0 high, 0 medium; no edit needed.
(implementation notes filled at implementation)
