# Tasks: MG-2454 Extends MG-343 Periodic checkpoint

**Input**: Design documents from `specs/2454-mg-2454-extends-mg-343-periodic-checkpoint/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/recovery-times.md, quickstart.md

**Tests**: requested by the spec (FR-009): one check program, three CTest names, one planted case per name.

**CTest regex (feature)**: `^backlog\.r8_181\.ac0[1-3]$`
**Regression regex (touched areas)**: `^core\.workspace_(checkpoint|recovery)_standalone$|pause_resume`
**Planted faults** (run inside each mode, must be rejected; research R5):
- ac01 `planted-no-draft-time`: scan result with `draftAge` cleared and `headTime` only (MG-343 as passed).
- ac02 `planted-no-item-time`: restored items listed without checkpoint id and time.
- ac03 `planted-no-resume-checkpoint`: the MG-370 resume sequence without the post-resume checkpoint.

## Phase 1: Setup

- [X] T001 (registered and ran, g7-final-2.log; the program key mg_core_tests already has its honesty entry, so governance.r6_test_honesty lists no group 7 defect; no core-step row needed by the gate filter) Register the program `checkpoint_residual_check` (mg_test_program, mg_core link, mg_apply_flags) and the tests `backlog.r8_181.ac01`, `backlog.r8_181.ac02`, `backlog.r8_181.ac03` (args `ac01`/`ac02`/`ac03`, PASS_REGULAR_EXPRESSION `checkpoint_residual_check: OK`, TIMEOUT 300) in tests/workspace_saving.cmake after the MG-346 block; add rows for the three names to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the gate core filter drops them, and an entry in tests/r6/end_user_paths/honesty-reasons.json for the new driver program
- [X] T002 (built, g7-build7.log; the three modes print OK, g7-final-2.log) Create tests/core_standalone/checkpoint_residual_check.cpp with the mode dispatch, the in-memory workspace setup used by tests/core_standalone/workspace_recovery_check.cpp, an injected clock and the `checkpoint_residual_check: OK` line

## Phase 2: Foundational

- [X] T003 (built, g7-build7.log) Add to include/midigenesis/workspace/startup_recovery.h: `enum class DraftAgeClass { Newer, Older, Same }`, `draftAgeClassName()` (newer | older | same), `struct DraftAge { DraftAgeClass cls; std::int64_t seconds; UtcTime draftTime; }`, `struct RestoredItem { std::string key; CheckpointId checkpoint; UtcTime time; }`, and the RecoveryScan fields `UtcTime headTime`, `std::optional<DraftAge> draftAge`, `std::vector<RestoredItem> restoredItems` ("at most kRecoveryListLimit", sorted key order); header comment cites MG-2454 and contracts/recovery-times.md

## Phase 3: User Story 1 - draft age apart from the saved score (P1)

**Goal**: FR-001..FR-003. **Independent test**: `backlog.r8_181.ac01`.

- [X] T004 [US1] (backlog.r8_181.ac01 passed, g7-final-2.log) In src/workspace/startup_recovery.cpp scanRecovery(): set `headTime = s.head.revision.createdAt`; when `s.checkpoint` exists set `draftAge` with `seconds = (checkpoint createdAt ms - headTime ms) / 1000` truncated toward zero and the class from its sign; no checkpoint leaves `draftAge` empty and changes nothing else
- [X] T005 [US1] (backlog.r8_181.ac01 passed, g7-final-2.log) Mode `ac01` in tests/core_standalone/checkpoint_residual_check.cpp: head at T1, checkpoint at T1+30 s -> newer/30; versions stored after a checkpoint -> older; same second -> same; no checkpoint -> no draftAge; a workspace written by the MG-346 check's helper (no MG-2454 values stored, none needed) scans with condition and reasons unchanged; then the planted `planted-no-draft-time` case must fail the same assertions

## Phase 4: User Story 2 - per-item checkpoint time (P1)

**Goal**: FR-004, FR-011. **Independent test**: `backlog.r8_181.ac02`.

- [X] T006 [US2] (backlog.r8_181.ac02 passed, g7-final-2.log) In src/workspace/startup_recovery.cpp scanRecovery(): parse the latest checkpoint's draft with `DraftBundle::parse` (include/midigenesis/workspace/plan_bridge.h); one RestoredItem per key with the checkpoint id and createdAt; a draft that is missing or not a bundle gives an empty list; never copy draft text into the scan
- [X] T007 [US2] (backlog.r8_181.ac02 passed, g7-final-2.log) Mode `ac02`: two keys (`mgl.source`, `session.view`) checkpointed at T2 -> two items with T2 and the checkpoint id; a checkpoint without drafts -> empty list; then the planted `planted-no-item-time` case must be rejected

## Phase 5: User Story 3 - post-resume checkpoint (P2)

**Goal**: FR-005..FR-007. **Independent test**: `backlog.r8_181.ac03`.

- [X] T008 [US3] (built, g7-build7.log; report.checkpoint checked in backlog.r8_181.ac03, g7-final-2.log) Add `std::optional<ws::CheckpointId> checkpoint` to ResumeReport in include/midigenesis/orchestration/pause_resume.h (comment: MG-2454, the post-resume stage checkpoint)
- [X] T009 [US3] (backlog.r8_181.ac03 passed, g7-final-2.log) In src/orchestration/pause_resume.cpp PauseControl::resume(): after the requeue loop and before appending `session.resumed`, read `song_->latestCheckpoint(branch)` and write `song_->checkpoint(branch, ws::CheckpointReason::Stage, <its draft or std::nullopt>, ws::Actor::user())`; on error return it (no resumed event); store the id in `report.checkpoint`; refusals above it stay unchanged and write nothing
- [X] T010 [US3] (backlog.r8_181.ac03 passed, g7-final-2.log) Mode `ac03`: pause (stage checkpoint P with a draft bundle), resume -> a new stage checkpoint later than P is the latest, its drafts equal P's, `report.checkpoint` names it; resume of a pausing (pause requested, not yet settled) session also writes it; read-only, running, closed and not-the-person refusals write no checkpoint; then the planted `planted-no-resume-checkpoint` sequence must be rejected

## Phase 6: Polish

- [X] T011 (feature tests passed, g7-final-2.log; core.workspace_checkpoint_standalone, core.workspace_recovery_standalone, core.pause_resume, test_pause_resume and test_pause_resume_sqlite passed, g7-regress.log; governance.interface_index passed after ee97214ea1, g7-gov.log; the three plants turned their tests red, g7-plants.tsv) Run the feature and regression regexes through the test token (quickstart.md); run `^governance\.(interface_index|r6_test_honesty)$`; confirm existing MG-343, MG-346 and MG-370 checks pass unchanged
- [ ] T012 [P] Record the studio display split (two times, age sentence, per-item times in src/gui) in the hand-back for the studio window slot
  Note (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; box left open for a re-read): The studio display (two times, age sentence, per-item times) is T013 of this feature.

## Dependencies

- T001-T002 -> T003 -> US1 (T004-T005), US2 (T006-T007) and US3 (T008-T010) -> T011.
- US1 and US2 both edit startup_recovery.cpp: do them in sequence. US3 touches other files and can run beside them.

## Parallel example

- T008-T010 (orchestration) in parallel with T004-T007 (workspace).

## Implementation strategy

- MVP: US1 (ac01). Then US2, then US3. One commit per story.

## Phase 7: Convergence

- [ ] T013 Show the draft age (newer, older or same, with the two times) and the per-item checkpoint times of ws::RecoveryScan in the studio recovery prompt (src/gui, after src/gui/document.cpp:1587), with a registered tier_gate test that opens a planted workspace and reads the shown text, per FR-010 and SC-001 (missing)

## Gate 4c review (2026-12-25)

- T012, T013 open: the studio display (FR-010) is a window split named only in plan.md; no split id in the ledger and nothing shown in src/gui.
