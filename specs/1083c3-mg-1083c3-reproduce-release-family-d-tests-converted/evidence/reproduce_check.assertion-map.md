# Assertion map: tests/r6/r7/reproduce_check.py (+ helpers of tests/r6/pipeline/reproduce/test_reproduce.py)

Old file at the slice start (blob of round8/mg-1083bcd-famd before T015). New: tests/r6/r7/repro_harness.cpp, cases
`reproduce` (RP-nnn, CTest evidence.r7_reproduce) and `tracks` (RT-nnn, evidence.r7_reproduce_tracks). Subjects:
old = the old evidence.py through `python -I <launcher>` (setup and the old side of `both`); new = `mg_evidence
reproduce`. Expected values: "hand" (literal in the source), "oracle" (the old tool's output), "self" (planted change
of the test's own data). Helper scope: only the test_reproduce.py functions the r7 checks called (committed_root,
tree_hashes, run_reproduce, drop_bytecode, edit_json); its case_* functions belong to governance.r6_reproduce_*,
mapped by MG-970 (specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/map-test_reproduce.md).
Counted checks: old 53 (reproduce) and 51 (tracks), new equal (evidence/new-run.txt).

## reproduce (evidence.r7_reproduce)

| Old line | Old check | New id | Expected | Notes |
|---|---|---|---|---|
| 144 | planted root is not the repository checkout | RP-001 | hand | |
| test_reproduce 57 | clean run exit 0, outcome complete (oracle run-all) | RP-S01 | hand | setup through the oracle |
| test_reproduce 71 | claims holm / claims table / tables exit 0 (oracle) | RP-S02..S04 | hand | one id per step |
| 88 | both: exit old == new | RP-010, 023, 031, 036, 041, 046, 051, 056 | oracle | per call site (base id) |
| 90 | both: new exit == want | base+1 | hand (0, 5, 3, 2, 5, 3) | |
| 91 | both: norm(report) equal after declared() | base+2 | oracle | structural, Python float spelling (research R3) |
| 96 | both: norm(stdout) equal | base+3 | oracle | |
| 99 | both: last error line equal when exit not 0/2/5 | base+4 | oracle | reached by missing build, no record |
| 151 | reproduced: outcome reproduced, compared.entries 2 | RP-015 | hand | |
| 159 | guard: exit 2 and "run of record" in stderr (x3) | RP-016, 018, 020 | hand | evidence tool only |
| 160 | guard: nothing written (x3) | RP-017, 019, 021 | hand | |
| 162 | committed files unchanged (tree_hashes) | RP-022 | self | |
| 73 | timing_listed started_utc (per tool) | RP-028 | hand + self | both tools listed |
| 73 | timing_listed wall_ms (per tool) | RP-029 | hand + self | |
| 185 | run_environment excluded and listed | RP-030 | hand | evidence tool only |
| 217 | planted report byte reported | RP-061 | self | |
| 108 (print) | timing lists differ | - | - | informational line kept, not a check |
| 219 (print) | comparison time | - | - | informational line kept |

## tracks (evidence.r7_reproduce_tracks)

| Old line | Old check | New id | Expected | Notes |
|---|---|---|---|---|
| 279 | planted root is not the repository checkout | RT-001 | hand | |
| test_reproduce 57, 71 | setup (clean run, claims, tables) | RT-S01..S04 | hand | |
| 294 | clean Track A/B/C: exit 0, counts.reproduced 2, schema, track | RT-010, 013, 016 | hand | |
| 297 | clean Track: report and stdout equal to the plain run | RT-011, 014, 017 | self | |
| 299 | clean Track: report_sha256 = sha256(report) | RT-012, 015, 018 | self | |
| 242 (track_case) | label and cause | RT-020, 023, 026, 029, 032, 036 | hand | per case |
| 245 | exit | RT-021, 024, 027, 030, 033, 037 | hand | |
| 247 | E82 stays reproduced | RT-022, 025, 028, 031, 034, 038 | hand | |
| 342 | input-note: E81 reproduced after restore | RT-035 | hand | |
| 356 | refusals: --track D, --causes alone exit 2 | RT-039, 040 | hand | |
| 363 | cause-file rules exit 5 naming the path | RT-041, 042, 043 | hand | |
| 369 | planted failing verdict caught | RT-044 | self | |

Ids RX-001..003 are new usage/crash guards (the old file raised instead); they never count on a passing run.

## Declared differences

- JSON edits are written with sorted keys (hb::pyDumps); the old edit_json kept insertion order. Both tools read the
  same edited file, so the byte form of a planted edit is never compared (research R4, spec Edge Cases).
- The planted table edit keeps LF line ends; the old write_text wrote CRLF on Windows. Same reason.
- The clean-run E-* folders are copied in sorted order (the old glob was sorted too).

## Reach (mutation proof)

From evidence/mutation-log.txt, mutation-log-2.txt and mutation-log-tracks.txt.

| Mutant | Case | Old | New | New ids reached |
|--------|------|-----|-----|-----------------|
| m_outcome_word | reproduce | fail (4) | fail (4) | RP-033, RP-034, RP-038, RP-039 |
| m_outcome_word | tracks | pass (0) | pass (0) | - |
| m_exit_validation | reproduce | fail (3) | fail (3) | RP-031, RP-036, RP-051 |
| m_exit_validation | tracks | pass (0) | pass (0) | - |
| m_exit_io | reproduce | fail (2) | fail (2) | RP-041, RP-056 |
| m_exit_io | tracks | pass (0) | pass (0) | - |
| m_build_missing | reproduce | fail (1) | fail (1) | RP-045 |
| m_build_missing | tracks | pass (0) | pass (0) | - |
| m_files_count | reproduce | fail (8) | fail (8) | RP-012, RP-013, RP-025, RP-026, RP-033, RP-034, RP-038, RP-039 |
| m_files_count | tracks | pass (0) | pass (0) | - |
| m_claim_header | reproduce | fail (14) | fail (14) | RP-010, RP-011, RP-012, RP-013, RP-015, RP-023, RP-024, RP-025, RP-026, RP-030, RP-033, RP-034, RP-038, RP-039 |
| m_claim_header | tracks | fail (4) | fail (4) | RT-010, RT-013, RT-016, RT-021 |
| m_release_step | reproduce | pass (0) | pass (0) | - |
| m_release_step | tracks | pass (0) | pass (0) | - |
| m_check_outcome | reproduce | pass (0) | pass (0) | - |
| m_check_outcome | tracks | pass (0) | pass (0) | - |
| m_readme_record | reproduce | pass (0) | pass (0) | - |
| m_readme_record | tracks | pass (0) | pass (0) | - |
| m_assembled | reproduce | pass (0) | pass (0) | - |
| m_assembled | tracks | pass (0) | pass (0) | - |
| m_run_name | reproduce | pass (0) | pass (0) | - |
| m_run_name | tracks | pass (0) | pass (0) | - |
| m_claim_header | reproduce | fail (14) | fail (14) | RP-010, RP-011, RP-012, RP-013, RP-015, RP-023, RP-024, RP-025, RP-026, RP-030, RP-033, RP-034, RP-038, RP-039 |
| m_claim_header | tracks | fail (4) | fail (4) | RT-010, RT-013, RT-016, RT-021 |
| m_wrong_build | reproduce | fail (1) | fail (1) | RP-054 |
| m_wrong_build | tracks | pass (0) | pass (0) | - |
| m_timing_class | reproduce | fail (2) | fail (2) | RP-028, RP-029 |
| m_timing_class | tracks | pass (0) | pass (0) | - |
| m_hash_mismatch | reproduce | pass (0) | pass (0) | - |
| m_hash_mismatch | tracks | pass (0) | pass (0) | - |
| m_claim_mismatch | reproduce | pass (0) | pass (0) | - |
| m_claim_mismatch | tracks | pass (0) | pass (0) | - |

Paired expected-value mutants for the tracks labels (mutation-log-tracks.txt; no oracle counterpart):

| Mutant | Old | New | New id |
|--------|-----|-----|--------|
| PT1 within-tolerance label | fail (1 of 51) | fail (1 of 51) | RT-020 |
| PT2 changed-input-hash cause | fail (1 of 51) | fail (1 of 51) | RT-032 |
| PT3 label after the input hash case | fail (1 of 51) | fail (1 of 51) | RT-035 |

`m_claim_header release` in mutation-log.txt did not start (0xc0000142); its rerun is in mutation-log-2.txt. Every case agrees (old and new verdict and failed-check count equal).
