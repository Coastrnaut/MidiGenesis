# Assertion map: tests/r6/r7/release_check.py (+ helpers of tests/r6/release/test_release.py)

Old file at the slice start. New: tests/r6/r7/repro_harness.cpp, case `release` (RL-nnn, CTest evidence.r7_release).
Subjects: old = the old evidence.py (`release`, and the setup); new = `mg_evidence release`. Helper scope: the
test_release.py functions the r7 check called (planted, release, edit_json) and through planted the test_reproduce.py
committed_root; the case_* functions belong to governance.r6_release_*, mapped by MG-971
(specs/971-mg-971-convert-orchestrator-journal-release/evidence/map-test_release.md). Counted checks: old 76, new equal.

| Old line | Old check | New id | Expected | Notes |
|---|---|---|---|---|
| 115 | planted root is not the repository checkout | RL-001 | hand | |
| test_reproduce 57, 71 | setup (clean run, claims holm/table, tables) | RL-S01..S04 | hand | |
| 85 | same_proc: exit old == new | RL-010, 022, 026, 030, 034, 038, 042..72 step 5, 077 | oracle | per call site (base id) |
| 87 | same_proc: new exit == want | base+1 | hand (0, 2, 3) | |
| 89 | same_proc: stdout equal (out blanked, citations blanked) | base+2 | oracle | |
| 91 | same_proc: last error line when exit not 0/2 | base+3 | oracle | missing run folder, check without manifest |
| 128 | assemble --run: each listed file equal (manifest cnorm) | RL-014 | oracle | one id, one check per file |
| 129 | assemble --run: output lists equal | RL-015 | oracle | |
| 133 | --dev-bin: both exit 0 | RL-016 | hand | |
| 140 | --dev-bin: manifest views equal | RL-017 | oracle | |
| 141 | --dev-bin: first step run-all exit 0 | RL-018 | hand | |
| 159 | taken stamp: exit 0 | RL-019 | hand | evidence tool only |
| 160 | taken stamp: view equal to the oracle's | RL-020 | oracle | |
| 162 | taken stamp: planted folders untouched | RL-021 | self | |
| 194 | check case outcome verified only when intact | RL-046, 051, 056, 061, 066, 071, 076 | hand | |
| 196 | planted root refs unchanged | RL-081 | self | |
| 199 | planted manifest byte reported | RL-082 | self | |

## Declared differences

- release edits use sorted keys plus "\n", as test_release.edit_json did (byte-identical form).
- The planted manuscript is written with LF; the old write_text wrote CRLF on Windows (both tools read the same file).

## Reach (mutation proof)

From evidence/mutation-log.txt and mutation-log-2.txt.

| Mutant | Case | Old | New | New ids reached |
|--------|------|-----|-----|-----------------|
| m_outcome_word | release | pass (0) | pass (0) | - |
| m_exit_validation | release | pass (0) | pass (0) | - |
| m_exit_io | release | fail (4) | fail (4) | RL-012, RL-014, RL-038, RL-077 |
| m_build_missing | release | pass (0) | pass (0) | - |
| m_files_count | release | pass (0) | pass (0) | - |
| m_release_step | release | fail (4) | fail (4) | RL-012, RL-014, RL-017, RL-020 |
| m_check_outcome | release | fail (1) | fail (1) | RL-044 |
| m_readme_record | release | fail (1) | fail (1) | RL-014 |
| m_assembled | release | pass (0) | pass (0) | - |
| m_run_name | release | pass (0) | pass (0) | - |
| m_claim_header | release | fail (2) | fail (2) | RL-014 |
| m_wrong_build | release | pass (0) | pass (0) | - |
| m_timing_class | release | pass (0) | pass (0) | - |
| m_hash_mismatch | release | fail (3) | fail (3) | RL-049, RL-054, RL-074 |
| m_claim_mismatch | release | fail (1) | fail (1) | RL-074 |

`m_claim_header release` in mutation-log.txt did not start (0xc0000142); its rerun is in mutation-log-2.txt. Every case agrees (old and new verdict and failed-check count equal).
