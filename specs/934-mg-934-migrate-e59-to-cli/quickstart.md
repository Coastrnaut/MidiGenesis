# Quickstart: validate the E59 migration (MG-934)

Prerequisites: MG-909, MG-907, MG-919, MG-899, MG-901, MG-902 and the shared entry command.

1. `mg_evidence entry describe --entry E59 --json`: constants census.
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e59$" --timeout 900` (three pins, refusals, overrides,
   key presence, equivalence).
3. `ctest --preset agent-ninja-release -R "^research\.r6_e59$"` (35 assertions on the oracle export).
4. By hand: `mg_evidence equiv run --entry E59 --old-rev <oracle> --inputs synthetic --dev-bin` with SONGS overridden
   to the development ids on both sides; `mg_evidence equiv compare --class I` for references and controls only.
5. `freeze --check` OK.

Never `--bin-root`, never registered mode, never out/r6-holdout or its backup.

## Evidence notes
- 2026-12-07 /speckit-analyze: 12/12 FR and 5/5 SC covered by T001-T020; 0 critical, 0 high, 0 medium; no edit needed.
(implementation notes filled at implementation)
