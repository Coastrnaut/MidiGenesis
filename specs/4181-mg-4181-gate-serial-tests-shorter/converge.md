# Outside converge: MG-4181 (the gate's one-at-a-time tests take less time)

Date: 2026-12-24. Commit: fc642405e1. Batch: batch-04 (outside converge, decision 446 A3, 5b).
Outcome: gaps (8 rows; the registrations are done, the proof runs and the after-gate figures are not).

Entry point: this is test scheduling, with no product entry point. The person runs the gate
(`cmake -DGATE_ACTION=run ... -P cmake/gate.cmake`, step test-product = `ctest --preset windows-msvc-ninja-product
--repeat until-pass:2 -j 24`), which reads the registrations: tests/cli/CMakeLists.txt:171-174, tests/evidence/CMakeLists.txt:146-148
and :255, tests/fault_injection.cmake:31, tests/fault_storage.cmake:24 and :47, tests/workspace_saving.cmake:84,
tests/qt/CMakeLists.txt:263-272. Gate 2 at fc642405e1 ran with the change (exit 0; the only rerun was test_credentials,
not one of the 15).

| Item | Where | Gate test / evidence | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 list of the 70 serial tests | evidence/serial-tests.tsv (71 lines) | document only, no registered check | the tsv reasons; not checked | no gate test |
| FR-002 three Story 1 tests parallel; receipts keeps its lock | tests/cli/CMakeLists.txt:174 (RESOURCE_LOCK experiment_review_scratch, no RUN_SERIAL); evidence CMakeLists :148, :255 | core.experiment_receipts (tier_gate) Passed; evidence.r7_run_entry and evidence.r6_fz01_freeze_tools (evidence,full,tier_gate) not in gate | MG-4181 comments | two of three not in gate |
| FR-003 twelve Story 2 tests parallel | fault_injection.cmake:31, fault_storage.cmake:24/:47, workspace_saving.cmake:84, qt/CMakeLists.txt:263-272 | test_crash_before_dispatch, test_crash_after_dispatch, test_crash_after_candidate, test_crash_during_approval, test_crash_during_manual_edit, test_fault_edit_race, test_fault_disk_access, test_workspace_powerloss, backlog.r8_172.ac01, backlog.r8_173.ac01, test_workspace_migration, test_workspace_persistence_e2e: all tier_gate, all Passed, no rerun | MG-4181 comments | none |
| FR-004 usability.task_success_smoke stays serial | unchanged registration | usability.task_success_smoke (tier_gate) Passed | none | none |
| FR-005 timing tests stay serial | unchanged | cli.r6_bench_smoke (bench,tier_gate) Passed; others unchanged | none | none |
| FR-006 atomic_bundles, morph_score_deep stay serial | unchanged | cli.experiment_atomic_bundles Passed; cli.morph_score_deep (tier_gate,windows_only) Passed | none | none |
| FR-007 no test, assertion, size or limit changed | evidence/proof.md "Settings and test sources" | comparison by an outside script; the CTest-listing comparison (quickstart step 1) not done | none | listing comparison not done |
| FR-008 five passes beside neighbours, reruns off | quickstart steps 1-3 | not run: proof.md "Not run yet: waiting for a slot (T010)" | none | proof runs not done |
| FR-009 reason next to each changed test | the MG-4181 comments above | read; no check | comments | none |
| FR-010 replaces MG-1198 FR-005 | evidence CMakeLists :146, :255 | as FR-002 | none | none |
| SC-001 70 listed | as FR-001 | as FR-001 | none | no gate test |
| SC-002 sources same, only scheduling differs | as FR-007 | as FR-007 | none | listing comparison not done |
| SC-003 five of five per changed test | as FR-008 | not run | none | proof runs not done |
| SC-004 serial part down at least 30% | gate test-product log | not measured; amendments/001.md does not exist | none | not measured |
| SC-005 first two gates, no failure of a changed test | gate 2 log | gate 2: 13 of 15 passed with no rerun; the two evidence tests did not run (label full); a second gate not yet | none | one gate, two tests absent |

Gaps
1. FR-008/SC-003: the five proof runs (T010) have not run.
2. FR-002/SC-005: evidence.r7_run_entry and evidence.r6_fz01_freeze_tools are labelled `full`, so the gate never runs them in parallel; their change is unproven in any gate.
3. SC-004/SC-005: the serial-part minutes of two gates are not reported (amendments/001.md missing).
4. FR-007/SC-002: the comparison on CTest's own listing is still to do.
5. FR-001/SC-001: the list is a document with no registered check (LOW).
