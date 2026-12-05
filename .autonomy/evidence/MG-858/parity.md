# MG-858 (R6-283) parity: Python scripts vs mg_repo_check subcommands

Driver: `python -I .autonomy/evidence/MG-858/parity_run.py old|new <mg_repo_check>` from the slot root, then the
same with `--ctest-list` (the slow ctest-list case, merged into each phase's results);
revision 1493331f6. Phase old ran the Python scripts before the quality report's renamed
evidence strings changed; phase new ran the CMake drivers (cmake/GateEvidence.cmake, cmake/QualityGate.cmake),
which start git (and ctest -N, the probe) and hand the output to `mg_repo_check gate-evidence|quality-gate`.
Verdict = exit code (mg_repo_check's, named by the driver), number of defect lines (`ERROR`, `REFUSED`,
self-test failure lines, scan hits) and the first 16 hex digits of the sha256 of the sorted defect lines;
`stdout` = the whole standard output is identical after replacing the slot path with `<root>`; `files` = the
written files (verify `--out` report, ctest -N list, run report and summary after mapping the three renamed
strings) are identical after newline normalization (the script wrote them with the platform newline, CRLF on
Windows; the port writes LF everywhere). Old standard output is decoded in the locale code page (Python writes
a pipe in cp1252 here), new output as UTF-8 (mg_repo_check writes UTF-8). Planted fixtures live under
out/ (not committed). Wall times are informational: the machine was shared with other slots' builds.
The ctest-list mode (a lead step, no test runs it) prints its progress lines through CMake `message()` on
standard error, with the same text the script printed on standard output; its list file is identical.

## gate-evidence (was scripts/gate_evidence_check.py)

| Case | Old exit / defects / digest | New | stdout | files | Verdict |
|---|---|---|---|---|---|
| current-tree | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | - | equal |
| manifests --latest 3 | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | - | equal |
| selftest | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | - | equal |
| fixture ci log missing a test | 1 / 2 / b2aebfa2d194eb38 | 1 / 2 / b2aebfa2d194eb38 | yes | yes | equal |
| fixture clean | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | yes | equal |
| fixture clean with gh ci log | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | yes | equal |
| fixture flaky pass | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | yes | equal |
| fixture no list no ci | 1 / 2 / 89885aa60f8b7aa8 | 1 / 2 / 89885aa60f8b7aa8 | yes | yes | equal |
| fixture planted ci failure | 1 / 1 / af233e8f34b3acff | 1 / 1 / af233e8f34b3acff | yes | yes | equal |
| fixture planted ci in progress | 1 / 1 / e7d062628f1da358 | 1 / 1 / e7d062628f1da358 | yes | yes | equal |
| fixture planted ci job failed | 1 / 1 / 799eb32d7ad16001 | 1 / 1 / 799eb32d7ad16001 | yes | yes | equal |
| fixture planted ci no run | 1 / 1 / 6303b30e116b604f | 1 / 1 / 6303b30e116b604f | yes | yes | equal |
| fixture planted ci other commit | 1 / 1 / dfb02f3b36b66d6d | 1 / 1 / dfb02f3b36b66d6d | yes | yes | equal |
| fixture planted ci test step missing | 1 / 1 / 5d51315a500036f1 | 1 / 1 / 5d51315a500036f1 | yes | yes | equal |
| fixture planted core build not core preset | 1 / 1 / c441fbc13f367431 | 1 / 1 / c441fbc13f367431 | yes | yes | equal |
| fixture planted dirty worktree | 1 / 1 / de6732cd1eab10db | 1 / 1 / de6732cd1eab10db | yes | yes | equal |
| fixture planted disabled test | 1 / 4 / 2a83f43785f7847d | 1 / 4 / 2a83f43785f7847d | yes | yes | equal |
| fixture planted extra test in log | 1 / 1 / 6bae98a4ba1bf290 | 1 / 1 / 6bae98a4ba1bf290 | yes | yes | equal |
| fixture planted failed summary | 1 / 1 / c9c2af5020289804 | 1 / 1 / c9c2af5020289804 | yes | yes | equal |
| fixture planted failed twice (retry failed) | 1 / 4 / 81653dd29b7f55a4 | 1 / 4 / 81653dd29b7f55a4 | yes | yes | equal |
| fixture planted failed twice, summary hidden | 1 / 2 / 6d0fb9d6d8e6b688 | 1 / 2 / 6d0fb9d6d8e6b688 | yes | yes | equal |
| fixture planted list of other revision | 1 / 1 / f692a3270a51ac25 | 1 / 1 / f692a3270a51ac25 | yes | yes | equal |
| fixture planted log hash mismatch | 1 / 1 / be25b21a0ce917bf | 1 / 1 / be25b21a0ce917bf | yes | yes | equal |
| fixture planted missing configure | 1 / 1 / 2af7379a620385f0 | 1 / 1 / 2af7379a620385f0 | yes | yes | equal |
| fixture planted missing core step | 1 / 1 / cd434cfd3e372513 | 1 / 1 / cd434cfd3e372513 | yes | yes | equal |
| fixture planted missing release tests | 1 / 1 / a7c886605d4d3752 | 1 / 1 / a7c886605d4d3752 | yes | yes | equal |
| fixture planted not run test | 1 / 1 / ae5204a4ed8edb0c | 1 / 1 / ae5204a4ed8edb0c | yes | yes | equal |
| fixture planted retry timed out | 1 / 4 / a658ab454d0fc9c6 | 1 / 4 / a658ab454d0fc9c6 | yes | yes | equal |
| fixture planted short commit | 1 / 2 / 006864768a63a434 | 1 / 2 / 006864768a63a434 | yes | yes | equal |
| fixture planted skipped test | 1 / 4 / 5db12fe6756f64e9 | 1 / 4 / 5db12fe6756f64e9 | yes | yes | equal |
| fixture planted step exit code | 1 / 1 / bc728ca03efca690 | 1 / 1 / bc728ca03efca690 | yes | yes | equal |
| fixture planted summary count mismatch | 1 / 1 / a05a0ee2961cf8fc | 1 / 1 / a05a0ee2961cf8fc | yes | yes | equal |
| fixture planted test not in log (missing) | 1 / 1 / 13a390d2c5b9e04e | 1 / 1 / 13a390d2c5b9e04e | yes | yes | equal |
| fixture planted unknown commit | 1 / 2 / 243317b279e13334 | 1 / 2 / 243317b279e13334 | yes | yes | equal |
| unreadable ledger | 2 / 1 / 3c732d06d4de8704 | 2 / 1 / 3c732d06d4de8704 | yes | - | equal |
| ledger without a passing record | 1 / 1 / b28a16296928d7f7 | 1 / 1 / b28a16296928d7f7 | yes | - | equal |
| verify missing manifest | 1 / 3 / dabb816d9d82d758 | 1 / 3 / dabb816d9d82d758 | yes | - | equal |
| ctest-list at HEAD | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | no | yes | equal |

## quality-gate (was scripts/quality_gate.py, tests/scripts/test_quality_gate.py)

| Case | Old exit / defects / digest | New | stdout | files | Verdict |
|---|---|---|---|---|---|
| current-tree | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | - | equal |
| check committed_report_passes | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | - | equal |
| check owner_criterion_marked_pass | 1 / 2 / f59e66daf3f1e09c | 1 / 2 / f59e66daf3f1e09c | yes | - | equal |
| check criterion_removed | 1 / 2 / 9243e90378d456dd | 1 / 2 / 9243e90378d456dd | yes | - | equal |
| check owner_criterion_removed | 1 / 2 / 0d6dd0655133e48f | 1 / 2 / 0d6dd0655133e48f | yes | - | equal |
| check static_result_edited | 1 / 2 / 78120097dd27be39 | 1 / 2 / 78120097dd27be39 | yes | - | equal |
| check recorded_run_missing_registered_test | 1 / 940 / 4ae1e1550fa0882c | 1 / 940 / 4ae1e1550fa0882c | yes | - | equal |
| check technical_verdict_inconsistent | 1 / 2 / 700117bac075262f | 1 / 2 / 700117bac075262f | yes | - | equal |
| check release_status_overclaim | 1 / 2 / 3a1b7a4448d85e58 | 1 / 2 / 3a1b7a4448d85e58 | yes | - | equal |
| check good_music_claim_overclaim | 1 / 2 / 1baabb1f8ba925ec | 1 / 2 / 1baabb1f8ba925ec | yes | - | equal |
| check failed_test_hidden | 1 / 2 / 579b66d1530ecdba | 1 / 2 / 579b66d1530ecdba | yes | - | equal |
| check committed_report_release_check | 1 / 939 / fa505c80c75bba9f | 1 / 939 / fa505c80c75bba9f | yes | - | equal |
| check missing file | 2 / 1 / ecb80c1c706c0bc2 | 2 / 1 / ecb80c1c706c0bc2 | yes | - | equal |
| check not json | 2 / 1 / bab3bdc9ff98d59e | 2 / 1 / bab3bdc9ff98d59e | yes | - | equal |
| scan current tree | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | - | equal |
| scan scanroot | 1 / 2 / 74e44814d64a2645 | 1 / 2 / 74e44814d64a2645 | yes | - | equal |
| scan secretroot | 1 / 2 / b5924877afbe57be | 1 / 2 / b5924877afbe57be | yes | - | equal |
| scan edgeroot | 1 / 26 / 66d0478f8f0bc5f4 | 1 / 26 / 66d0478f8f0bc5f4 | yes | - | equal |
| run mini root | 0 / 0 / e3b0c44298fc1c14 | 0 / 0 / e3b0c44298fc1c14 | yes | yes | equal |
| run bad junit | 2 / 1 / fabc7815eed25eef | 2 / 1 / fabc7815eed25eef | yes | - | equal |

## stdout differences (verdicts above)

- gate-evidence / ctest-list at HEAD: old only `windows-msvc-release: 1330 tests at 1493331f6a95 | windows-msvc-core-debug: 622 tests at 1493331f6a95 | windows-msvc-core-release: 621 tests at 1493331f6a95 | written <root>\out\mg858\parity\ctl\list-old.txt`; new only ``

## Wall times (SC-005, informational, same machine and load class)

| Run | Old (Python) s | New (driver + mg_repo_check) s |
|---|---|---|
| governance.quality_gate (check, current tree) | 18.09 | 3.19 |
| governance.quality_gate_negative (old harness vs `negative`) | 19.76 | 4.51 |
| governance.gate_evidence (manifests) | 0.36 | 0.34 |
| governance.gate_evidence_negative (self-test) | 2.6 | 0.59 |

Old harness exit 0; new negative exit 0 (`quality-gate negative: OK (13 cases)`).

Overall: all verdicts equal.
