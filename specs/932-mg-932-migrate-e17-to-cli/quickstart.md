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
- Oracle revision: d95a6d4e2ac5d345d15d1d5f59b1ad2ebd55faf7 (after the C29 change to e17; `MG_R7_ORACLE_M1_REV`,
  fixture `evidence.r7_oracle_e17`; `research.r6_e17` loads the old module from `MG_R7_ORACLE`).
- `research.r7_equiv_e17` (tests/r6/e17/test_e17_entry.py): P over 15 scripted scenarios (the old test's Sim: base,
  crash, counts, route, seeds, exploratory, tampered and the six T018 pinned violations) with result, raw.json,
  exclusions, checks and calls identical; S on five development songs x seeds 9201/9202 through the runner on real
  binaries (raw table, realised SMF and call log identical; the degenerate infinite interval ends both runs, old
  ValueError and new exit 1), condition 9 key presence on that real output, condition 5 (no voice separation: old
  KeyError, new exit 5), condition 10 planted missing keys and the kept-SMF mismatch, describe census, overrides and
  the check-result case. Run counts are in the hand-back of the group.
- Record: docs/lab/engineering/rounds/round7/equivalence/e17.md.
- Reversible decisions R1-R4 (top of tools/evidence/entries/e17.cpp and e17.md): no `entry step --step record` (the
  record is computed in analyze; T005 is met by that path, wording note for the lead), steps `route` and `scored`,
  seam_table.cpp not edited, malformed SMF exit 5; SEEDS and VARIANT_SET_SHA256 overridable in test mode; tests in the
  Python harness (as accepted for E59). Open: T015 (seam-table cross-check), see e17.md.
