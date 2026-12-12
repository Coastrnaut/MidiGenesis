# Assertion map: tests/r6/r7/run_all_check.py (evidence.r7_run_all)

Old file: tests/r6/r7/run_all_check.py at c0bab139a (with pipeline_plant.Pipeline and its tool switch).
New: tests/r6/r7/pipeline_harness.cpp `--case run_all` (RA ids). Expected values: H = hand-written in the new
source, O = the oracle's (pre-MG-964 evidence.py) own output on the same planted root.

| Old line | Old check | New id | Expected |
|---------:|-----------|--------|----------|
| 115 | O1 dry-run exit 0 for both tools | RA-001 | H (0) |
| 119 | O1 dry-run plan equal (CRLF of the old tool folded) and not empty | RA-002 | O |
| 124 | O1 usage `--jobs 9` exit 2 for both | RA-003 | H (2) |
| 124 | O1 usage `--only E999` exit 2 for both | RA-004 | H (2) |
| 124 | O1 usage `--bin-root x --dev-bin y` exit 2 for both | RA-005 | H (2) |
| 87 | O2 exit parity | RA-006 | O |
| 89 | O2 stdout documents equal (manifest_sha256 blanked) | RA-007 | O |
| 91 | O2 plan.json/summary.json present in both or neither (per file) | RA-008 | O |
| 93 | O2 plan.json/summary.json equal (per file) | RA-009 | O |
| 96 | O2 bundle content entries equal | RA-010 | O |
| 97 | O2 content roots equal | RA-011 | O |
| 131 | O2 statuses E83 ran, E84 failed, E85 blocked_by, E86 not_run | RA-012 | H |
| 137 | O2 bundle has content | RA-013 | H |
| 140 | planted content byte is reported | RA-014 | H |
| 165 | journal torn/damaged/unlisted: resume results equal (per case) | RA-015 | O |
| 166 | damaged journal: stale_journal | RA-016 | H |
| 167 | unlisted file: first_rerun reason `unlisted file: E-81/extra.txt` | RA-017 | H |
| 87-97 | o2-hash: the six both() checks | RA-018..023 | O |
| 180 | E82 plan row entry_hash_mismatch and summary outcome entry_hash_mismatch | RA-024 | H |
| 193 | new only: runner result without outcome, exit 5, `missing_key: outcome in E-81/result.json` | RA-025 | H |
| 205 | new only: entry timeout, runner_exit null, `runner timeout`, no runner.log | RA-026 | H |
| (crash) | an exception or a missing oracle stopped the old script | RA-000 | harness error, always a failure |

RA-025 and RA-026 have no oracle side in the old test either (fixed-input guards of mg_evidence alone).

## Reach (mutation proof)

From evidence/mutation-log.txt (old and new verdicts agree in every case, with equal failed-check counts):

| Mutant | Old failed | New failed | New ids reached |
|--------|-----------:|-----------:|-----------------|
| base | 0 of 32 | 0 of 32 | - |
| m_exit_io (io exit 3 -> 4; no run-all case exits 3, so a control here) | 0 | 0 | - |
| m_unlisted (`unlisted file:` reason) | 1 | 1 | RA-015 |
| m_stale (`stale_journal` outcome word) | 1 | 1 | RA-015 |
| m_blocked (`blocked_by` status word) | 8 | 8 | RA-007, RA-009, RA-010, RA-011, RA-019, RA-021, RA-022, RA-023 |

RA-016/017 (hand values on the new side) are not reached by an oracle mutant by design: the oracle mutant changes only
the old side, so the agreement check RA-015 is the one that must fire, and it does.
