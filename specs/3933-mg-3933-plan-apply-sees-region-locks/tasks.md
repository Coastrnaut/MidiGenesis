# Tasks: Plans and workbench proposals respect locked bars

**Input**: Design documents from `specs/3933-mg-3933-plan-apply-sees-region-locks/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/plan-lock-check.md

**Tests**: requested by the specification (SC-001 to SC-005).

**Organization**: by user story.

## Phase 1: Setup

Nothing to set up: no new file, target or dependency.

## Phase 2: Foundational

- [X] T001 In `tests/unit/test_mgl_editor_support.cpp`, `detectsLocks`: a song with only a region lock counts as locked, and one whose stored region locks cannot be read too (FR-001)
- [X] T002 In `src/mgl/editor.cpp` and `include/midigenesis/mgl/editor.h`, let `compositionHasLocks` answer yes for region locks and unreadable ones; in `src/orchestration/fix_preview.cpp` remove the copy `hasLocks` and use it (FR-001, FR-009)

**Checkpoint**: plans are compiled over a song with only region locks.

## Phase 3: User Story 1 - A plan leaves my locked bars alone (Priority: P1)

**Goal**: preview, Apply and Load plan refuse a plan that changes locked bars, before anything changes.

**Independent Test**: a song whose only lock is a region lock on bars 5 to 8 of one track, two plans, four places.

- [X] T003 [P] [US1] In `tests/gui/test_mgl_editor.cpp` add `regionLockStopsThePlan`: classic song and song folder; the refused preview has the problem `locks.refused` with the id, bars and reason of the lock, shows the outline, and Apply is off; Apply by call changes neither song, undo steps nor versions; the second plan is applied, bars and lock are unchanged; the seed changed after an accepted preview is checked again
- [X] T004 [P] [US1] In `tests/gui/test_composer_workbench.cpp` add `loadPlanKeepsRegionLock`: the same two plans by Load plan in both song forms; error code `workbench.bad_plan`, the text of the rule in status and problems; the song folder case also covers the plan commands, which use the same `ws::compilePlan`
- [X] T005 [US1] In `src/gui/mgl_editor.h` and `src/gui/mgl_editor.cpp`, preview and Apply compile with the chosen seed over a locked song and ask `orch::checkLocksBeforeSaving` with `ControllerSource::PlanOnly` as in contracts/plan-lock-check.md; Apply of a classic song uses that one compile
- [X] T006 [US1] In `src/gui/composer_workbench.cpp`, `loadPlanText` asks the same rule after the compile and before the song changes

**Checkpoint**: story 1 holds in all four places.

## Phase 4: User Story 2 - A proposal that reaches locked bars is refused at the comparison (Priority: P1)

**Goal**: the comparison names the lock and Approve stays off.

**Independent Test**: loudness, transpose and phrase proposals over a locked section and over a region lock.

- [X] T007 [P] [US2] In `tests/unit/test_composer_workbench_core.cpp` extend `lockDigestTracksLocks` (AC-3: a note inside a locked section or region, a region lock added, changed, removed, a note outside; partial locks; unreadable locks) and add `lockedBarsRefuseProposals` (three kinds of proposal, section and region, one outside is approved, offered proposals never reach locked bars)
- [X] T008 [P] [US2] In `tests/core_standalone/composer_workbench_check.cpp` add the region lock case, so that every preset runs it, and a plan that ends before the locked bars (refused by the rule)
- [X] T009 [P] [US2] In `tests/gui/test_composer_workbench.cpp` add `comparisonNamesTheRegionLock`: a chord proposal moved to a locked bar is refused by the comparison with the lock named and Approve off; moved to another bar it is approved; both song forms
- [X] T010 [US2] In `src/orchestration/workbench.cpp` and `include/midigenesis/orchestration/workbench.h`: `lockSnapshot` writes `regions` and `bars` "only when not empty" (data-model.md); `applies`, `preview` and `approvedComposition` ask the rule and compare the record

**Checkpoint**: story 2 holds.

## Phase 5: User Story 3 - Songs without such locks behave as before (Priority: P2)

**Goal**: no byte differs.

**Independent Test**: the song made from a plan equals a direct compile; the record has its five old keys.

- [X] T011 [US3] In `tests/unit/test_composer_workbench_core.cpp` add `songsWithoutBarLocksAreAsBefore`: over a song without locks the loaded plan equals a direct compile without base; with a locked track, note or chord it equals a direct compile over that song; the record of such a song has exactly the keys tracks, notes, chords, sections and planLocks

## Phase 6: Polish & Cross-Cutting Concerns

- [X] T014 [US2] In `src/workspace/plan_bridge.cpp` leave the region locks out of `sameMusic` (FR-010), and in `tests/core_standalone/workspace_plan_bridge_check.cpp` add `checkLockedBarsKeepAttached`; found by `comparisonNamesTheRegionLock` in a song folder
- [X] T012 Build `mg_core_tests mg_qt_tests mg_studio_tests midigenesis midigenesis_ws` and run the tests of quickstart.md, `mgl.` , `cli.` plan and fix preview tests and the evidence kit's scoped tests
- [X] T013 Plant the three faults of quickstart.md, note which tests fail, take them back; write `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3933-results.md` (result: 6 of 6 tests of quickstart.md passed, planted faults caught: 3933a by detectsLocks, regionLockStopsThePlan, loadPlanKeepsRegionLock; 3933b by composer_workbench_check.cpp, lockDigestTracksLockedBars, lockedBarsRefuseProposals and more; 3933c by workspace_plan_bridge_check.cpp, comparisonNamesTheRegionLock; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3933-results.md)

## Dependencies & Execution Order

T001, T002 first. Story 1 needs T002. Story 2 needs nothing of story 1. Story 3 tests need T002 and T010. T012 needs all, T013 needs T012.

### Parallel Example

T003 and T007 touch different files; T004 and T009 share one file and run after each other.

## Implementation Strategy

MVP: phases 2 and 3 (no locked bar is lost by a plan). Then story 2, then the comparison with before.
