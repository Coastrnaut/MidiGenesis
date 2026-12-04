# Tasks: MG-375 Full song workflow

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/full-song.md, quickstart.md
**Tests**: required (test-first).

## Phase 1: Setup

- [X] T001 Register `core.full_song_standalone` (tests/CMakeLists.txt, links mg_core, every preset)
- [X] T002 Header include/midigenesis/orchestration/full_song_workflow.h as in contracts/full-song.md with a red-phase stub src/orchestration/full_song_workflow.cpp

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/full_song_mocks.h: scripted mock providers (plan-only and tool-use) answering each window request from the offline reference, a deterministic first-attempt error (a note one bar outside the window) for windows whose index is a multiple of 5, usage reported per call, isMock true
- [X] T004 Write tests/core_standalone/full_song_check.cpp: offline run, both mock runs, comparison, budget exhaustion, approval; print the reports and comparison JSON
- [X] T005 Build and record the red phase in .autonomy/evidence/MG-375/red-phase.log

## Phase 3: User Story 1 - staged offline study (P1)

- [X] T006 [US1] Implement referenceStudyRequest, offlineReference, studySkeleton, studyWindows (8-bar windows inside sections), studyPlan (TaskGraph with the stage edges), windowPatch (onset in window, sustains clipped at the section end) and windowScope
- [X] T007 [US1] Implement runFullSongWorkflow stages: plan (skeleton via saveCandidate), foundation/rhythm/orchestration (two MG-373 batches each, even then odd windows, base = previous merged draft), review (MG-374 loop, critiqueRounds), final report (tracks, bars, seconds, section bars, notes outside windows, clipped notes, metrics)
- [X] T008 [US1] Tests: offline final draft has 7 tracks, 160 bars, |seconds - 300| < 1, sections 16/32/32/16/48/16, 0 notes outside their windows, every stage merged its jobs with 0 conflicts; main unchanged; the person's approval of the final draft makes main equal to it; an approval prepared before a manual edit on main is refused as stale (main keeps the edit)

## Phase 4: User Story 2 - plan-only versus tool-use (P1)

- [X] T009 [US2] Implement the provider jobs: request JSON, SharedBudgetProvider per job, ingestion pre-check and repair turns (maxRepairs), tool-use via runToolLoop with the MG-374 tools bound to the batch base; counters (calls, tool calls, repairs, tokens)
- [X] T010 [US2] Implement FullSongReport::toJson and compareReports (mg.fullsong.report/1, mg.fullsong.compare/1, mock label and statement)
- [X] T011 [US2] Tests: both mock variants complete with the same final metrics as offline; repairTurns equals the number of error windows; tool-use calls = plan-only calls + tool turns; comparison lists every metric with delta 0 and the resource differences; mock labels present
- [X] T012 [US2] Test: a shared budget too small for the run leaves later windows budget_exhausted and sends nothing more

## Phase 5: User Story 3 - real run gated (P1)

- [X] T013 [US3] Tests: every report carries realRun "pending owner approval (MG-375 real gate)" and mock = true; a variant without a provider factory is refused (orch.fullsong.provider)

## Phase 6: Polish

- [X] T014 [P] Research note docs/round3/research/mg-375-full-song-workflow.md, source S745 in the register, Markdown register and research-review inventory
- [X] T015 Release build + ctest (`full_song|parallel_roles|durable_critique`), Qt-free core build + ctest; save the comparison JSON in .autonomy/evidence/MG-375/
- [X] T016 Commit the feature set

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish.

## Phase 7: Convergence

- [X] T017 Add a check in tests/core_standalone/full_song_check.cpp with a mock that stays invalid on one window after every repair: that window is quarantined and reported in its stage, every other window is merged, repairTurns counts the repairs per US1/AC3 and Spec Edge Cases (partial)
- [X] T018 Align data-model.md: stages store the merged draft per batch (per-window candidates only for conflicts, ParallelOptions::storeJobCandidates = false) per FR-002 (partial)

## Follow-up (research mismatch item 12, 2026-12-03; defect fix, no Spec Kit run)

- [X] F001 The full-song critique/revision loop was reachable only through `real_validation fullsong` (a test tool).
  Product routes, offline only (deterministic engines, no provider): `FullSongOptions::request` (unset = the reference
  study), CLI verb `midigenesis_ws compose DIR [--preset] [--seed] [--tempo] [--key] [--form] [--title] [--rounds 0..3]`
  and MCP song tool `song.compose_draft` (candidate.write, `midigenesis_ws_mcp --grant-propose`). Every stage and kept
  round is a draft candidate; main is never written; the review stage reports the newest kept round's branch. Tests
  `core.revision_route_compose`, `workspace.ws_compose_cli`; evidence .autonomy/evidence/MG-375/fix-12-red.log and
  fix-12-green.log. spec.md/plan.md unchanged (stale-evidence rule).
