# Reproduction Track C1: re-verification of the pre-freeze equivalence evidence (XR-08, research, 2026-12-09)

Label: "equivalence of the simplified experiment code on development inputs, before the freeze". This is a record
check. It is not a reproduction of any result.

Definition: [rev13-reproduction-plan.md](../../research-review-audit/rev13-reproduction-plan.md) section 5, step C1.
Checklist row: [x06-research-closeout-checklist.md](../../research-review-audit/x06-research-closeout-checklist.md)
XR-08. Pins: [reproduction-rules.md](reproduction-rules.md), "Record pins".

Method. Nothing was built, run or tested. Committed files were read with `git show` and `git merge-base`. The six
gate logs and the manifest of MG-963/20261209T200610Z were read by direct path under `.autonomy/evidence/MG-963/`
and hashed with `sha256sum`. For comparison, the MG-963 run that the ledger records (20261209T185826Z) was hashed
in the same folder. No other evidence folder, no out/ folder and no holdout path was opened. The ledger was read
from origin/main (244efc807).

## Part 1. Record check of the MG-769 freeze (summary)

Full table: [track-c1-record-check.md](../../research-review-audit/track-c1-record-check.md) (c094637f9).

- Freeze record 3b30d4a9b: evidence-build.json (43dd397e...), freeze-env.json (0e65b221...) and qt-listing.txt
  (3aa654f4...) hash to their pins. The source commit is 3190b5597. All 102 predecessor records are pass and their
  revisions are ancestors of the freeze commit. **Pass.**
- Bin-root manifest cddd8b152: file hash f3557d99... equals its pin; 46 rows; the 8 tool rows equal the freeze
  record. **Pass.**
- Record pins in reproduction-rules.md: all equal. **Pass.**
- Post-freeze gate MG-769/20261209T213937Z on 06b90be17: the gate commit descends from the freeze and adds no build
  input. The ledger entry agrees with the freeze record. Its logs and the 2007/2007 and 921/921 counts are not in
  git, so they rest on the ledger alone. **Pass for the record chain; counts not verifiable from commits.**
- Commit chain freeze, record, gate commit, manifest, pass record: linear. **Pass.**

No hash mismatch was found in part 1.

## Part 2. MG-963 equivalence evidence

### 2.1 Gate MG-963/20261209T200610Z: hashes

The manifest names `source_revision` 3190b5597e03c27e7654af6060f7b9c455e4675c, `worktree_dirty` false, six steps,
all exit code 0.

| File | Recomputed sha256 | Recorded value | Result |
|---|---|---|---|
| manifest.json | fc1c979172f1b2e1e5aa1048c4ee36cb6381ec8d2afd0f2d1efc41dd4f9340e1 | fc1c9791... (baseline-readiness-note, plan section 5, XR-08) | Pass |
| configure.log | 5764e9fa0ce862a9f486d9c0df4c2d89be41d1f4622550b5332aac171fc83d68 | manifest | Pass |
| build-release.log | 843538712513c5aac5bc034cef39d4f3afc7df71804e1116722e55680b5c3178 | manifest | Pass |
| test-release.log | ee46abe241bca359f712a28a005ed73ed4600b36710ba0cd15664cd2896618a4 | manifest; ee46abe2... (baseline-readiness-note, plan) | Pass |
| core-configure.log | d9fc4a5fb295ae82712ab50d313fa45be9873123df9b6f2de23751af3b47f56d | manifest | Pass |
| core-build-release.log | 83497da569b02fdd69409d077a403f63bbd2cd62d9d6a39200499866f6232083 | manifest | Pass |
| core-test-release.log | a15ca3b9d0d9dcc6368e81b3e8b7429efd5f3e4d31cc74d27ace3dc57bdd43af | manifest; a15ca3b9... (baseline-readiness-note) | Pass |
| known-flaky.txt | e3b0c442... (empty file) | baseline-readiness-note: "known-flaky empty" | Pass |

Ledger citation. The MG-963 ledger entry on origin/main does not cite this run. It records pass on run
20261209T185826Z at d477a5040 (the previous candidate). The strings 20261209T200610Z, fc1c9791 and ee46abe2 do not
occur in the ledger. The 200610Z values are cited only in committed research docs (baseline-readiness-note,
rev13 plan, X06 checklist). For completeness, the six log hashes of the ledger's run 185826Z were recomputed: all six
equal the ledger's `log_sha256` values (configure eeabe0bf..., build-release 3cc0f34b..., test-release 3b22274d...,
core-configure e67dd474..., core-build-release 275c84f5..., core-test-release 9f007edc...). That run also shows
2007/2007, research.r7_runner_slim passed, and 67 r7_equiv lines passed.

Result: **pass**. Every hash equals its recorded value. Citation gap (not a custody finding): the gate on the freeze
commit is not in the ledger; the plan's wording "as cited in the ledger" does not hold for this run.

### 2.2 Test verdicts in test-release.log (200610Z)

- Summary: "100% tests passed out of 2007". Four tests are skipped by design (mcp.export_musicxml_xsd,
  export.musicxml_xsd, governance.r6_corpus_census, governance.r6_critique_stored_corpus). Core:
  "100% tests passed out of 921", one skipped (mcp.export_musicxml_xsd).
- r7_equiv_* tests: 66 started, 66 passed, none failed, none started twice. They are 64 `research.r7_equiv_*` (42
  entry tests and 22 `_failing_verdict` tests) and 2 `evidence.r7_equiv_*` (compare, refuses_registered).
  `governance.r7_equivalence_report` also passed (0.12 s).
- research.r7_runner_slim (test #963): started once, "Passed 408.72 sec", at position 1849/2007, right after
  research.r7_equiv_e15 ended. No rerun line. known-flaky.txt is empty.
- The runner_slim flake. The post-experiments sweep (row 2) names a flake in gate GD, where the test passed only on
  the rerun. This log does not show it: one attempt, passed. The ledger's run 185826Z also passed it on one attempt
  (446.69 s). The E06/E29 serial comparison commit 88f7998ee (per-side timeout option) is an ancestor of 3190b5597.

Result: **pass**. Every r7_equiv_* test and research.r7_runner_slim passed on the freeze commit, on the first
attempt.

### 2.3 Equivalence report against the log

Report: docs/lab/engineering/rounds/round7/equivalence-report.md. Status line "complete". Last change aa4893a8e
(2026-12-08 17:57 EST), before the freeze.

| Check | Result |
|---|---|
| sha256 at 3190b5597, at origin/main and at research HEAD | e3ad11fc31474b889a66ba9b4d0a3b735ef2f081b11bd626beff416fdbb3ad1a at all three. No committed record states a hash for the report, so this shows only that it is unchanged since the freeze |
| r7_equiv_* tests the report names | 59 distinct names. All 59 passed in the log. None named in the report is missing from the log |
| Tests in the log not named in the report | 7, all passed: evidence.r7_equiv_compare, evidence.r7_equiv_refuses_registered and the `_failing_verdict` tests of E13, E14, E15, E26, E60. Extra coverage, not a mismatch |
| Row verdicts | 42 entries: 29 `pass`, 13 `deviation`. A `deviation` row means "unproven" under condition 8, not a failing test, so it does not conflict with a passing test |
| Orchestration O9 (thin wrappers) | Report says pass, citing the MG-963 and MG-964 wrapper proof; orchestration.md names research.r7_runner_slim among O9's tests. The log shows it passed |
| governance.r7_equivalence_report | Passed in the log |

Result: **pass**. The report's verdicts agree with the log. The report itself was not re-run (C1 runs nothing).

### 2.4 Deviation item 26

Text: docs/lab/paper/deviations.md item 26 (appended 643e27ab7, owner-approved 2026-12-08). Its line hashes to
c10ed8a3... at 3190b5597, at origin/main and at research HEAD, so it is unchanged since the freeze.

Open D items (13): D2 (E04), D3 (E07), D5 (E13), D7 (E15), D8 (E17), D10 (E32), D14 (E44), D16 (E49), D17 (E50),
D18 (E51), D20 (E56), D21 (E57), D22 (E58). Closed (14): D1, D4, D6, D9, D11, D12, D13, D15, D19, D23, D24, D25,
D26, D27.

| Check | Result |
|---|---|
| Open set equals the report's "Open items" | Pass. The report lists D1-D27; the 14 marked CLOSED and the 13 open ones match item 26 exactly |
| Open set equals the report's 13 `deviation` rows | Pass. Same 13 entries |
| Open set equals plan section 5 | Pass |
| D27 condition ("once the E06 log cites its planted not_run case") | Met. The report's E06 row and Open items say D27 closed in the log (research check 7528259ff) |
| Item 26 says "no log reports a field that differs" | Consistent. The gate shows every equivalence test passed. The open items are gaps in proof, which a passing test does not close |
| D7 asks for the tool-safety fuzz to be rechecked on the release build | Informational. The release log shows cli.r6_toolsafety_fuzz passed (0.33 s). The log does not show whether this is the recheck D7 means. D7 stays open |

Result: **pass**. Item 26 describes what the log and the report show.

## Verdicts

| Item | Verdict |
|---|---|
| Freeze record (part 1) | Pass |
| Bin-root manifest (part 1) | Pass |
| Record pins (part 1) | Pass |
| Post-freeze gate MG-769/20261209T213937Z (part 1) | Pass for the record chain; logs and counts not verifiable from commits |
| Gate MG-963/20261209T200610Z hashes | Pass. All 8 files equal the manifest and the cited values |
| r7_equiv_* verdicts | Pass. 66 of 66 passed, first attempt |
| research.r7_runner_slim | Pass. One attempt, 408.72 s; the GD flake does not appear |
| Equivalence report against the log | Pass. 59 of 59 named tests passed; report unchanged since the freeze |
| Deviation item 26 | Pass. 13 open items match the report and the plan |

**Overall C1 verdict: pass.** No hash differs, so there is no custody finding for the PM. Two gaps remain:

1. The MG-963 ledger entry records run 20261209T185826Z on d477a5040, not the gate on the freeze commit. The
   200610Z run and its hashes are cited only in research docs. Both runs were hashed and both are consistent.
2. No committed record states a hash for the equivalence report or for the 200610Z gate logs other than the manifest
   and the baseline-readiness note. The report hash above is the first one written down.
