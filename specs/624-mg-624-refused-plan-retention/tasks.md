# Tasks: Refused plan retention (MG-624)

**Input**: design documents in `specs/624-mg-624-refused-plan-retention/`
**Tests**: required (constitution V, test-first; red-phase log in `.autonomy/evidence/MG-624/`).

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-624/` and register the new tests in `tests/round5_refused_plan.cmake` (core check `core.refused_plan`, Qt test `test_refused_plan_archive`, GUI test `test_refused_plan_view` serial) included once from `tests/CMakeLists.txt`

## Phase 2: Foundational (tests first, red phase)

- [X] T002 [P] Write `tests/core_standalone/refused_plan_check.cpp`: mock provider with two invalid replies -> refused outcome and `history()` hold `refusedMgl`; every reason `line:col` line <= text line count; no-MGL reply keeps no text; repair invalid (reasons updated, text kept, still refused), repair valid (proposed, `personRepaired`, adoptable), non-person actor `orch.llmplan.not_permitted`, not-refused `orch.llmplan.not_refused`, empty / >64 KiB `orch.llmplan.repair_text`, read-only `ws.service.read_only`; provider send count stays 2; no revision/branch head change before adoption
- [X] T003 [P] Write `tests/workspace_qt/test_refused_plan_archive.cpp`: SQLite song with a refused attempt; default archive -> backup manifest `excluded` lists `local_only_drafts`, blob absent in the archived database, imported attempt reports `refusedMglMissing`; `ArchiveLocalDrafts::Included` keeps it; local backup keeps it; a checkpoint-referenced draft blob is never removed; accepted repaired plan stays
- [X] T004 [P] Write `tests/gui/test_refused_plan_view.cpp` (offscreen): flow with a mock provider refusing twice; panel shows "Show refused plan"; dialog lists reasons as text and the kept MGL; "Check again" with invalid text keeps Plan step with new reasons; with valid text the flow reaches Review and emits `planReady`; mock request count unchanged; widgets have accessible names and keyboard focus
- [X] T005 Build Release, run the three tests, save the failing output as `.autonomy/evidence/MG-624/red-phase.log`

## Phase 3: User Story 1 - keep the refused plan beside its reasons (P1)

- [X] T006 [US1] Extend `include/midigenesis/orchestration/llm_song_plan.h`: `LlmPlanOutcome::refusedMgl`, `PlanAttemptView::{refusedMgl, refusedMglHash, refusedMglMissing, repairs}`, `PlanProvenance::personRepaired` (serialized only when true), `kLlmPlanRepairEvent = "plan.llm.repair"`, `kLocalOnlyDraftField = "localOnlyDraft"`
- [X] T007 [US1] In `src/orchestration/llm_song_plan.cpp` keep `check.mgl` (<= 64 KiB) on refusal; `storeResult` writes it as a `draft` blob in the result transaction and sets `localOnlyDraft`; `history()` reads it back (missing blob -> `refusedMglMissing`)
- [X] T008 [US1] `src/composer/ai_song_flow.cpp`: refused note says the refused text is kept and can be shown and repaired
- [X] T009 [US1] `tests/tools/real_validation.cpp` aisong: report `refused_mgl_hash` and `refused_mgl_bytes`

## Phase 4: User Story 2 - view and repair locally (P1)

- [X] T010 [US2] `SongSessionPlanner::repairRefused(attempt, text, base, actor)` in `llm_song_plan.h/.cpp` per contracts/refused-plan.md: person only, refused attempts only, text 1..65536 bytes, `checkLlmPlanReply`, `plan.llm.repair` event + local-only draft blob, valid -> `brief` blobs for MGL and draft, status proposed; `history()` folds repairs
- [X] T011 [US2] `src/gui/ai_song_flow.h/.cpp`: `refusedAttempt()`, `checkRepair()`, `saveRepair()`; panel button "Show refused plan" (visible only when the latest attempt is refused)
- [X] T012 [US2] `src/gui/refused_plan_dialog.h/.cpp`: reasons list (code, position, message), editable plain-text MGL, "Check again", "Close"; accessible names; keyboard reachable; result text after each check

## Phase 5: User Story 3 - local by default (P2)

- [X] T013 [US3] `include/midigenesis/workspace/backup.h`, `src/workspace/backup.cpp`: `kLocalOnlyDraftsExclusion`, `BackupRequest::includeLocalOnlyDrafts = true`, add to scrub list when false
- [X] T014 [US3] `include/midigenesis/workspace/archive.h`, `src/workspace/archive.cpp`: `ArchiveLocalDrafts { Excluded, Included }`, `ArchiveRequest::localDrafts = Excluded` -> backup flag
- [X] T015 [US3] `src/workspace_qt/sqlite_store.cpp` `snapshotInto`: accept `local_only_drafts`; constant DELETE of draft blobs referenced by an event's `$.localOnlyDraft` and by no checkpoint, on the copy only; update the `store.h` comment

## Phase 6: Polish

- [X] T016 Green run: Release build, targeted ctest (new + `core.llm_song_plan`, `core.ai_song_flow`, `test_ai_song_flow`, `test_workspace_archive`, workspace backup/archive checks), core release build + core tests; logs in `.autonomy/evidence/MG-624/`
- [X] T017 Merge main, rerun the targeted tests, commit scoped (no AI attribution)

## Dependencies

T001 -> T002..T004 -> T005 -> US1 (T006-T009) -> US2 (T010-T012); US3 (T013-T015) after T005, independent of US1/US2 except the test fixture. T016 after all; T017 last.

## Parallel examples

T002, T003, T004 (different files). T013/T014 with T010.

## Implementation strategy

MVP = US1 (text kept and readable). Then US3 (privacy of archives), then US2 (repair UI).
