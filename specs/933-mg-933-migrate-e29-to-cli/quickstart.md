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
- Oracle revision: d95a6d4e2ac5d345d15d1d5f59b1ad2ebd55faf7 (`MG_R7_ORACLE_M1_REV`, fixture `evidence.r7_oracle_e29`;
  `research.r6_e29` and `research.r6_e29_dry_run` load the old module from `MG_R7_ORACLE`).
- `research.r7_equiv_e29` (tests/r6/e29/test_e29_entry.py): S (one development plan, seed 11, every arm) equiv compare
  identical, run files byte-identical, call log identical; P over the nine scripted scenarios of test_e29.py result,
  run files, exclusions, songs and calls identical; condition 5 (`auto run` without result.run: old KeyError, new exit
  5) and condition 10 (records, checks, revision missing -> exit 5); T016 trace cross-check on three offline runs;
  describe census, overrides and the check-result case. Run counts are in the hand-back of the group.
- Fixes found by the S run: `evaluation.seams` is optional (the decision log drops it, autonomy_log.cpp:20); a
  range-for over a temporary's member in the L-R/L-G/L-S secondaries (stray key and an access violation) fixed.
- T022: `mg_evidence tables` writes `E-29/ties_*` into numbers.md from the E-29 raw table, naming the path.
- Record: docs/lab/engineering/rounds/round7/equivalence/e29.md.
- Reversible decisions: no `auto log --trace` call in the step list (the trace is computed from the recorded `auto
  log`, so the call log stays identical; T004 needs no extra link and `auto log --trace` is used only by the T016
  cross-check); SONG_IDS and CASES overridable in test mode; the E29 tests live in the Python harness instead of
  test_entries.cpp and equiv_entry.cmake (as accepted for E59).
