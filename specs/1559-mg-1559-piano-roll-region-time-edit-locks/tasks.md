# Tasks: Time locks and edit locks on piano roll regions (MG-1559)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/region-lock-aspect.md](contracts/region-lock-aspect.md)

**Tests**: requested by the ledger acceptance (`backlog.cap_0192.ac06_time_and_edit_locks`).

## Phase 1: Setup

- [ ] T001 Confirm the readers of `RegionLock` that must keep working unchanged (src/mgl/compiler.cpp, src/workspace/selective_merge.cpp, src/workspace/scope_check.cpp, src/cli/studio/studio_edit.cpp) need no edit: they read `kinds`, which stays `notes` for the new kinds

## Phase 2: Foundational (Qt-free core)

- [ ] T002 Add `std::string aspect = "all"` to `RegionLock` and `regionAspectText` in include/midigenesis/core/region_locks.h
- [ ] T003 In src/core/region_locks.cpp: validation `region.bad_aspect` ("values other than all/time/edit, and when not all and kinds != notes"); JSON writes "aspect" only when not "all"; parser accepts 7 fields or 8 with "aspect"
- [ ] T004 In src/core/region_locks.cpp: `regionMaterialChanged` per aspect (time: track, id, start, duration of notes sounding in range; edit: notes sounding in range before OR after, matched by id: presence, track, pitch, velocity, articulation, motif)
- [ ] T005 In src/core/region_locks.cpp: `describeLockViolations` writes "(time lock; reason: ...)" / "(edit lock; reason: ...)"; full locks unchanged

## Phase 3: User Stories 1 and 2 - time lock and edit lock (P1)

**Independent test**: `mg_core_tests region_lock_aspects_check`.

- [ ] T006 [US1] [US2] Write tests/core_standalone/region_lock_aspects_check.cpp: edits through the piano roll edit path (`roll::applyEdit` move, resize, velocity, pitch, create, delete) checked with `orch::lockViolations` and `describeLockViolations` for time, edit and full locks; move out of and into the region; uncovered track; bytes of a full lock unchanged; bad aspect refused
- [ ] T007 [US1] [US2] Register `backlog.cap_0192.ac06_time_and_edit_locks` in tests/arrangement.cmake

## Phase 4: User Story 3 - choose the kind (P2)

- [ ] T008 [US3] Add `aspect` to `arrange::RegionLockRequest`; `regionLockFor` sets kinds = notes for time/edit and refuses chord scope (`region.bad_aspect`); `regionLockText` names the kind, in include/midigenesis/arrange/region_locks.h and src/arrange/region_locks.cpp
- [ ] T009 [US3] Add the "Protects" combo (`regionLockAspect`: Everything / Time only (start and length) / Edits only (pitch, velocity)) in src/gui/region_lock_panel.h/.cpp
- [ ] T010 [US3] Add slot `timeAndEditLocks` to tests/gui/test_region_lock_panel.cpp (list line names the kind; chord scope with time only refused)

## Phase 5: Polish

- [ ] T011 Build `mg_core_tests` and `mg_studio_tests` (build token) and run `backlog.cap_0192.ac06`, `core.region_locks`, `test_region_lock_panel`, plus the region-lock readers' tests (`-R "region|lock"`)
- [ ] T012 Re-run the targeted tests after the final `git merge main`

## Dependencies

T002 → T003 → T004 → T005 → T006 → T007; T008 after T003; T009 → T010 after T008; T011, T012 last.

## Parallel example

T008..T010 (arrange and panel) can proceed while T006 is written.

## Implementation strategy

MVP = US1 + US2 (shared check); US3 adds the person's choice in the panel.
