# Outside converge: MG-4426 (tests and the gate clean up their temporary folders)

- Date: 2026-12-24
- Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z)
- Batch: batch-04 (outside converge, decision 446 A3, 5b)
- Outcome: gaps
- Gaps: 3 (FR-010..FR-014 + SC-004: their test is not in the gate; FR-015: its tests are not in the gate and the leak check of T011 does not exist; SC-003 test-runner plants not done)

Tooling feature: there is no product entry point. The entry points are the ones a person runs: any `ctest` run (every test program
starts in tests/support/mg_test_runner_main.cpp:57 -> tests/support/mg_temp_root.h `RunTemp`) and the gate
(`cmake -DGATE_ACTION=run ... -P cmake/gate.cmake`). Results: C:/GIT/MidiGenesis-tmp/spec6-logs/gate2/conv/gate2-results-02.tsv.

| Item | Caller from entry point | Gate test | User-facing text (checked?) | Gap |
|---|---|---|---|---|
| FR-001, FR-002, SC-001 | ctest -> mg_test_runner_main.cpp:57 `RunTemp` -> mg_temp_root.h (folder made; `~RunTemp` removes it, read-only files too) | core.test_temp_root (tier_gate, Passed; tests/governance/temp_root_test.cmake part 1) | n/a | none |
| FR-003, FR-005, SC-002 | same, `sweep` / `removeLeftOver` at start | core.test_temp_root (part 4) | n/a | none |
| FR-004, FR-006 | `RunNote` hold, child `join` | core.test_temp_root (parts 5-7) | n/a | none |
| FR-007 | `MG_KEEP_TEMP=1` (mg_temp_root.h, mg_temp_dir.h) | core.test_temp_root (part 2) | kept folder path printed (checked) | none |
| FR-008 | no folder: runs as before | core.test_temp_root (part 3) | n/a | none |
| FR-009 | tests/support/mg_test_main.h `QtTestIsolation` removes Qt user-data folders of swept runs | core.test_temp_root (temp_root_test.cmake:170-186, Qt probe tests/qt/temp_root_qt_probe.cpp, registered in tests/temp_root.cmake:7) | n/a | none |
| FR-010, FR-011 | cmake/gate.cmake `_gate_temp_open` :579-587, test steps only, `_gate_temp_close` :612 (called :1738) | governance.r6_gate_temp: labels `full,tier_fast,tier_gate`, **not in the gate** (no result in gate 2). The gate 2 log itself shows it working: "test steps use the run temp folder .../mgg-1224082002" and "run temp folder removed" (C:/GIT/MidiGenesis-tmp/gate-1223g2c.log) | gate log lines (not checked by a gate test) | test not in the gate |
| FR-012 | `_gate_temp_sweep` :556 | governance.r6_gate_temp (not in the gate) | n/a | same gap |
| FR-013, FR-014 | `_gate_prune_temp` :624 (called :2143), `_gate_prune_off` :395 | governance.r6_gate_temp (not in the gate) | "output says so" (checked only by that test) | same gap |
| SC-004 | as FR-011 | governance.r6_gate_temp (not in the gate) | n/a | same gap |
| FR-015 | tests/r6/e04/test_e04_entry.py, e50, e56, e58 remove the old side | evidence.r7_oracle_e04 / e56 / e58: labels `evidence,full,tier_gate`, not in the gate; `governance.temp_leak_extended` (T011) is not registered | n/a | not in the gate; T011 open |
| FR-016, SC-006 | docs/guides/build.md "Tests under load" (:629-632) | read | by reading | none |
| SC-003 | gate part: plants listed below (author's run); test-runner part (mg_temp_root.h rules) not planted (T015 open) | n/a | n/a | test-runner plants missing |
| SC-005 | only the shared start routine and the four Python tests changed | by the file list | n/a | none |

## Gaps

1. FR-010..FR-014, SC-004: the only test, governance.r6_gate_temp, carries the label `full`, so the product gate does not run it. Either drop `full` from it or accept CI as its proof.
2. FR-015: the four comparison tests carry `full` and do not run in the gate; T011 (make them subjects of a leak check `governance.temp_leak_extended`) is not done and that test does not exist.
3. SC-003: T015 (take each keeping rule of mg_temp_root.h out in turn, the test must fail) is not done.

Convergence phase 8 appended to tasks.md: T017 for gap 1; T011 and T015 already name gaps 2 and 3.

## Rules taken out, one at a time (gate part)

Each time test B failed in the cases named here.

| Rule taken out | Case that failed |
|---|---|
| a held folder stays | held: the folder of a gate that runs stays |
| used less than an hour ago stays | just used |
| no note: stays | no note |
| only names of the exact form | similar name |
| protected names are looked for inside a folder that goes | protected; 24 hours: a protected name below an old entry |
| protected entries are left out of the removal | protected; 24 hours: a protected name below an old entry |
| the 24 hour rule skips protected names | 24 hours: an entry with a protected name |
| the 24 hour rule skips gate folders | no note |
| the 24 hour rule skips work folders of Git | 24 hours: a work folder of Git |
| the switches | switches: ... remove nothing |
| MG_KEEP_TEMP=1 keeps the own folder | switches: MG_KEEP_TEMP=1 keeps the folder of a passed gate |
| kept after a failure | failure: the folder stays |
| test steps only | pass: another step keeps the shared folder |
| names with `;` and `[` are handled | free (odd names included); protected: the rest around it goes |
| the gate holds its folder | pass: the gate holds the folder while the step runs |
| a workflow step knows the folder | workflow: the step uses it; the last step removes it |

The same for the rules in mg_temp_root.h needs a build (T015).
