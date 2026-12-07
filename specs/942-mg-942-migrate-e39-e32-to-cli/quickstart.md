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
