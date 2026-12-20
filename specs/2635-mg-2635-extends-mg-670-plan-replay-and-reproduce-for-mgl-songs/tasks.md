# Tasks: Reproduce names the decision that saved the plan (MG-2635)

**Input**: spec.md, plan.md, data-model.md, contracts/reproduce-plan-saved-by.md
**Tests**: requested (backlog.r8_362.ac01)

## Phase 1: Setup

- [x] T001 Read the workspace branch of cmdReproduce and the version record fields in src/cli/studio/studio_reproduce.cpp and include/midigenesis/workspace/store.h

## Phase 2: User Story 1 - See which decision saved the plan (P1)

**Independent test**: backlog.r8_362.ac01.

- [x] T002 [US1] Walk first parents from the replayed version with snapshotAt while "planState Attached and planHash equal" (at most 10,000 steps; an unreadable parent or the bound sets complete false) in src/cli/studio/studio_reproduce.cpp
- [x] T003 [US1] Write result.plan_saved_by {revision, sequence, author, reason, operation ("create", the change kind, or "unknown"), plan_hash, carried_forward, complete} for workspace sources only in src/cli/studio/studio_reproduce.cpp
- [x] T004 [US1] Add plan_saved_by to the command's output schema in src/cli/studio/studio_reproduce.cpp
- [x] T005 [US1] Write tests/cli/studio/reproduce/test_mg2635_plan_saved_by.cpp: import main-02 with a seed (saving = import version, carried_forward false); studio plan apply main-01 on the head (saving = apply version, different plan_hash); --revision <import version> names the import version; file source has no plan_saved_by; repeat gives the same plan_saved_by
- [x] T006 [US1] Register backlog.r8_362.ac01 (mg_qt_tests, in the Qt block, offscreen) in tests/cli/CMakeLists.txt

## Phase 3: Polish

- [ ] T007 Regenerate tests/resources/generated/reference/interfaces/interface-index.json if the schema change is indexed; honesty entry if required
- [ ] T008 Build the test target; run `^(backlog\.r8_362\.ac01|cli\.r6_studio_reproduce_mgl)$`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008.

## Implementation Strategy

MVP = US1 (the only story).
