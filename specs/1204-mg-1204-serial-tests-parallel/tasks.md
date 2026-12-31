# Tasks: Serial tests off the gate's serial chain (MG-1204)

**Input**: specs/1204-mg-1204-serial-tests-parallel/ (spec.md, plan.md, research.md, data-model.md, contracts/shard-contract.md, quickstart.md)
EVD = specs/1204-mg-1204-serial-tests-parallel/evidence. Builds and ctest only through the build/test token pools.

## Phase 1: Setup

- [x] T001 Record the before state: `ctest -N -V` properties of cli.r6_studio_client_cli_parity, cli.r6_operator_authored_replay and test_review_hub (RUN_SERIAL) from origin/main 2eb9ba710 in EVD/listing-before.txt

## Phase 2: Foundational

- [x] T002 Unsharded counts: run tests/r6/operator/client/client_parity.cmake and tests/r6/operator/driver/authored_replay.cmake by hand with `cmake -P` and no -DSHARD (1/1); save their summary lines in EVD/counts.md

## Phase 3: User Story 1 - The two CLI checks run as parallel shards (P1)

**Independent test**: the eight shards pass; summed counts equal T002.

- [x] T003 [P] [US1] `-DSHARD=K/N` case filter (index i mod N = K-1, default 1/1, summary gains "shard") in tests/r6/operator/client/client_parity.cmake
- [x] T004 [P] [US1] `-DSHARD=K/N` unit filter (deduplicated songs in sorted order, then the three hazards) in tests/r6/operator/driver/authored_replay.cmake
- [x] T005 [US1] Register 4 shards per check in tests/r6/operator/client/client.cmake: old name = shard 1, `_2.._4`; WORK `mg752_cp<K>` or `mg752_ar<K>`, temp root `<WORK>_tmp`, PROCESSORS 6, COST (parity 80, replay 60), no RUN_SERIAL; same label, timeout and pass pattern
- [x] T006 [US1] Build; run the 8 shards at -j 24; sum the counts against T002 in EVD/counts.md; write EVD/test-name-map.md (case/unit index -> test)
- [x] T007 [US1] Planted failure: temporarily add `problem('planted')` for the first case/unit of each shard in both scripts; all 8 shards fail; record in EVD/planted.md; revert

## Phase 4: User Story 2 - Review hub under the Qt window lock (P2)

**Independent test**: test_review_hub passes 20/20 under qt-offscreen beside the other window tests.

- [x] T008 [P] [US2] tests/gui/test_review_hub.cpp: settle() delivers posted events before processing events; QTRY_COMPARE in shellSectionSurvivesRestart and simpleLevelHistoryByCtrl5
- [x] T009 [US2] tests/studio_pages.cmake: test_review_hub RESOURCE_LOCK qt-offscreen instead of RUN_SERIAL, comment with the MG-1200 failure and this change

## Phase 5: User Story 3 - Proof and record (P1)

- [x] T010 [US3] `ctest --repeat until-fail:20 -j 24` on the 8 shards, test_review_hub, test_levels, test_role_views_dock and test_ab_audition with a build or gate on the machine; EVD/repeat-20.md; a test that fails goes back to RUN_SERIAL with the observed reason
- [x] T011 [US3] EVD/od-r8-15-rows.md: one row per changed or added test (9 rows)

## Phase 6: Polish

- [x] T012 `ctest -R "^(governance|docs)\.|^build\.tier"` plus tests/r6 operator and the gui window tests through the test pool; EVD/targeted-tests.txt
- [x] T013 (replaced, not done: SC-004a takes the place of SC-004 (amendment 001 part 3, ruling 559) and nobody made timing.md; independent reader: yes, as "replaced", C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1, kept as reads-g34d-block1.md, sha256 e95547ca30, read at cd0451833d, and before C:/GIT/MidiGenesis-tmp/closeout/reads-g22-d.md part 3; the owner's answer of 12-30 21:08 on text-only boxes, closeout/owner-answers-gate-17.txt) After two gates: per-test times from the manifests into EVD/timing.md (SC-004; measured only)

## Dependencies

T001-T002 before T006. T003/T004/T008 are independent files [P]. T005 after T003/T004. T010 after T006 and T009. T013 after the merge.

## Implementation strategy

US1 first (8.5 of the ~9 serial minutes), then US2, then the joint ×20 proof. The code for T003-T005, T008 and T009 is
drafted in commit "MG-1204 WIP"; those tasks are ticked only after the build and T006/T010 pass.

## Phase 7: Convergence

- [x] T014 Get the lead's decision on governance.no_round_wording (tests area 1408 > 1402 from the six new shard rows of tests/test-audit.tsv), then rerun T012 and record it in EVD/targeted-tests.txt per T012 / SC-001 (partial)
- [x] T015 Record in EVD/od-r8-15-rows.md why tests/test-audit.tsv changed (governance.test_audit_complete needs the six shard rows; written by test-audit --write) per FR-006 (unrequested)
- [x] T016 Show a concurrent build or gate during the x20 proof (token holder log or a rerun beside a gate) in EVD/repeat-20.md per FR-005 (partial)

## Phase 8: Convergence

- [x] T017 (half of it is a text; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-g22-d.md part 2, sha256 2033239298, amendment read at 4c70fcd2d8; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt. The reason is recorded: amendment 001 part 1, text by research from its reading J1204, and the comment in tests/studio_pages.cmake; the test half is proven: test_review_hub, no. 2058, Passed without the lock in gate 22 on b40115a3d4, C:/GIT/MidiGenesis/.claude/worktrees/gate/.autonomy/evidence/MG-1807/20261230T111809Z/test-product.log, sha256 67e8e96f51) Give test_review_hub RESOURCE_LOCK qt-offscreen (tests/studio_pages.cmake:68) as FR-004 requires, or record why it runs without a lock, per FR-004 (partial)
- [x] T018 (the decision: they stay outside the gate, amendments/001.md part 2; its condition is met by windows-ci run 52902340646 on main at 2f0b813928: cli.r6_studio_client_cli_parity no. 3483 and shard2 to shard4 no. 6486 to 6488 Passed with 93, 93, 93 and 92 cases, cli.r6_operator_authored_replay no. 3488 and shard2 to shard4 no. 6489 to 6491 Passed with 24 calls each, 0 problems in all 8; the client last changed in acfffbb87f, before that run; lines kept in C:/GIT/MidiGenesis-tmp/closeout/ci-lines-low-1-1231.txt, sha256 858d1774f2; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-low-1-fixed-1231.md, section MG-1204, sha256 7a7634b9c5, read at 8bac560fe5) Decide whether the 8 sharded parity/replay tests (now labelled `full`) belong in the gate, and record the decision, per FR-001..FR-003 and SC-003 (partial) 2026-12-30: all 8 passed with case counts in windows-ci run 52648030020 on a14ae37733 (evidence/ci-full-run.md), but the client changed afterwards; the next full run on main can meet the condition of amendment 001.
- [x] T019 (a text; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-g22-d.md part 3, sha256 2033239298, amendment read at 4c70fcd2d8; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt; ruling 559: amendment 001 part 3 retires the measurement; SC-004 not met, replaced by SC-004a) Close or retire the SC-004 timing measurement (T013) now that the sharded checks are outside the gate per SC-004 (partial)

## Gate 4c review (2026-12-25)

- T013, T017 and T019 were open on that day; amendment 001 answers them (2026-12-30).
- T018 open: no recorded decision on the 8 sharded parity/replay tests labelled full.
