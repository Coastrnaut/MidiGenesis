# Quickstart: validating MG-942

Prerequisites: M1 entry framework, G7a/G7b stats (MG-899..905), G1 (MG-906..909) on main; a Release build of
mg_evidence and midigenesis_ws in the slot (build slot only; this planning step is doc-only).

1. `mg_evidence entry describe --entry E39 --json` and `--entry E32`: every constant of contracts/entry-e39.md and
   entry-e32.md with the old value; only RESAMPLES overridable.
2. Pinned and refusal tests: `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e(39|32)$"` (through the build
   token). Expected: OK lines only on ok outcomes; the planted failing-verdict case fails as designed inside the test.
3. Old tests on the oracle export: `ctest ... -R "^research\.r6_e(39|32)$"`: pass with only the load path changed.
4. Equivalence: `mg_evidence equiv run --entry E39 --old-rev <merge-base> --inputs synthetic --dev-bin <bin>` and
   `--entry E32 --inputs dev|planted`; every field identical or within the Track B tolerance; write the reports
   docs/lab/engineering/rounds/round7/equivalence/e39.md and e32.md (no S-input estimate written into the report).
5. `freeze --check` OK; `git diff --stat` shows no change under frozen entry text, claim-table rules, registry,
   decision-rules.md or pre-run rows.
6. Never: `--bin-root`, registered inputs, out/r6-holdout or its backup; any find/grep under out/ prunes out/r6-holdout
   first.

## Implementation record (MG-942 T001, 2026-12-07)

- Oracle revision: main 19d282eb1d8c339f3a994fb4cb1cc9d2f7f16ffa (the branch's merge of main before the rewrites; chores
  C29 and C35 are on it, so the old E39 zero_differences is the C29-fixed count and E32 declares
  RAW_TABLE_NOT_REPRESENTABLE). CTest fixtures `evidence.r7_oracle_e39`, `evidence.r7_oracle_e32`.
- Divergence notes (reversible lead decisions): M1's E59 on main proves equivalence with a Python harness per entry
  (tests/r6/e59/test_e59_entry.py), not a shared tests/evidence/entries/equiv_entry.cmake or test_entries.cpp; MG-942
  follows main's pattern (tests/r6/e39/test_e39_entry.py, tests/r6/e32/test_e32_entry.py), comparing the oracle in
  process with the new analysis field by field and file by file instead of through `mg_evidence equiv run`. The R1/R8
  unit cases (missing --root, unknown stage, analysis_error type) are asserted there.
- R1 is implemented in the shared `entry analyze` (`--root`, `--stage`, `--code`); M1 to M4 on their branches add
  `entry step` but no root/stage argument, so R1 stays.
- T005 (raw-table writer) is not needed by E39 or E32 and moves to MG-943 with E50, its only user in this group.
