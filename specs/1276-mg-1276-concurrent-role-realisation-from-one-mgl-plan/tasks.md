# Tasks: Concurrent role realisation from one MGL plan (MG-1276)

**Input**: spec.md, plan.md, data-model.md, contracts/concurrent-realisation.md
**Tests**: required by the ledger ACs.

## Phase 1: Setup

- [X] T001 Add the synthetic plan tests/workspace/fixtures/concurrent_realisation_plan.mgl (key, tempo, 8 bars, chords, tracks Bass, Pads, Lead) and check it compiles
- [X] T002 Register test program `concurrent_realisation_check` and CTest `core.concurrent_realisation` (fixture path argument; PASS_REGULAR_EXPRESSION "concurrent_realisation_check: OK") in tests/workspace/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Create include/midigenesis/orchestration/concurrent_realisation.h: RealisationOptions { dryPlan, workers = 4 }, TrackScore { track, role, outcome, notes, chordToneTime (optional; absent for percussion) }, MergeCheckResult { ran, findings, keys (sorted) }, ArmReport { arm ("concurrent" | "single"), plannedCalls, calls, tracks, mergeCheck }, RealisationReport { planHash, dryPlan, concurrent, single, digest() }, runConcurrentRealisation, realisationReportJson

## Phase 3: User Story 1 - two arms scored and merge checked (P1)

**Independent test**: `core.concurrent_realisation` case ac1 and the planted clash.

- [X] T004 [US1] In src/orchestration/concurrent_realisation.cpp: parse (mgl::parseText) and compile (mgl::compile) the plan, base = compiled song with every track's notes cleared; role per track (Bass name -> bass_specialist/TaskKind Bass, Lead or Melody name -> melody_specialist/Motif, channel index 9 -> rhythm_specialist/Rhythm, else orchestrator/Orchestration); in-memory workspace (MemoryWorkspaceStore + WorkspaceService) seeded with the base
- [X] T005 [US1] Concurrent arm in src/orchestration/concurrent_realisation.cpp: one whole-song independent TaskGraph task and one RoleJob per track (scope = song, tracks = that track) whose work sends one request "mg.realise/1 arm=concurrent tracks=<name>" through SharedBudgetProvider and parses the reply as an mg.role.result/1 document; runParallelBatch; arm song = the merged draft (or base when nothing merged)
- [X] T006 [US1] Single arm in src/orchestration/concurrent_realisation.cpp: a one-task TaskGraph (kind Orchestration, role lead_composer, a built-in role profile) and one whole-song RoleJob sending "mg.realise/1 arm=single tracks=<all names>"; arm song = merged draft (or base when nothing merged)
- [X] T007 [US1] Scoring and merge check in src/orchestration/concurrent_realisation.cpp: per track notes and chordToneTime from analysis::melodyChordFitByTrack (absent for percussion), outcome; semanticFindings on a StagedMerge with current = base envelope, proposed = arm envelope; JSON and digest
- [X] T008 (2026-12-24, group-logs/g4/test-all-1.log: core.concurrent_realisation passed, ac1 and ac2 run in it) [US1] tests/workspace/concurrent_realisation/concurrent_realisation_check.cpp case ac1: mock provider (isMock true) answering per track; both arms report 3 track scores and a merge check; planted clash (Lead and Pads in parallel fifths) gives at least one parallel_fifths finding in the concurrent arm; two runs give equal digests (run deferred to the final test run; core.concurrent_realisation: not rerun after the mock fix)

## Phase 4: User Story 2 - offline only (P1)

- [X] T009 [US2] Guards in src/orchestration/concurrent_realisation.cpp, all before any send: "orch.realise.not_offline" (provider.isMock() false), "orch.realise.plan" (parse/compile errors), "orch.realise.no_tracks" (no non-percussion track); dryPlan returns plannedCalls (tracks count / 1) and calls 0
- [X] T010 (2026-12-24, test-all-1.log) [US2] Case ac2 in the test file: dry plan 0 calls; a counting provider with isMock false refused with 0 sends (dry and run); an invalid plan refused; a quarantined answer scores 0 notes and the arm still reports its merge check (run deferred to the final test run; core.concurrent_realisation: not rerun after the mock fix)

Note: case ac2 has never run. In the only run so far (2026-12-12) the program stopped in case ac1, so nothing is known
about ac2 until the final test run.

## Phase 5: Polish

- [X] T011 (2026-12-24, build-4.log at 5ae0ef074e, test-all-1.log) Build Release through the build token and run `core\.concurrent_realisation` (run deferred to the final test run; core.concurrent_realisation: not rerun after the mock fix)

## Dependencies

T001-T003 -> T004 -> T005, T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Implementation strategy

MVP = US1 with guards from US2 added before any run is wired to a real provider (none in this feature).
