---
description: "Task list for MG-2662 edit-op routes refuse alike, look-alike sibling intact"
---

# Tasks: MG-2662

**Input**: specs/2662-mg-2662-extends-mg-689-edit-op-and-lock-commands/ (plan.md, spec.md, research.md, data-model.md, contracts/test-contract.md)
**Tests**: this feature is test-only (FR-001..FR-006).

## Phase 1: Setup

- [ ] T001 Keep RESUME.md in the spec folder current while in progress (delete it in the last commit)

## Phase 2: Foundational

- [ ] T002 Add mode `mg2662` with case filter `routes|sibling` to the argument handling of tests/cli/studio/edit/studio_edit_core_check.cpp (modes `ops` and `locks` unchanged)

## Phase 3: User Story 1 - Both routes refuse alike (P1)

- [ ] T003 [US1] `routesRefuseAlike()` in tests/cli/studio/edit/studio_edit_core_check.cpp: for each data-model.md row range/missing/locked, run the CLI on one copy (expect exit and code: range "exit 5 `studio.validation.ops`", missing "exit 5 `studio.validation.ops` naming 99999", locked "exit 7 `ws.service.locked` naming Bass"; store state unchanged) and the studio path (roll::applyEdit on the bridge score; expect `pianoroll.edit_out_of_range`, `pianoroll.note_missing`, `pianoroll.track_locked` or a bridge `ws.service.locked`; score, head revision id and content hash unchanged) on an identical copy
- [ ] T004 [US1] Schema-breaking CLI files (pitch 200, unknown op, extra field) refused by running validation, nothing written, in the same function
- [ ] T005 [US1] Register `core.mg2662_edit_routes_refuse_alike` in tests/core/CMakeLists.txt (`r6_studio_edit_check mg2662 <schema> routes`, PASS_REGULAR_EXPRESSION "r6_studio_edit_check: OK")

## Phase 4: User Story 2 - Sibling intact, stale refused (P1)

- [ ] T006 [US2] `siblingIntact()` in tests/cli/studio/edit/studio_edit_core_check.cpp: seed a look-alike of Lead bar 2 (same track, start, duration, pitch, velocity, new id) as the person; remove A: diff == {A}, B unchanged; modify B velocity on a fresh copy: diff == {B}, A unchanged; tracks ids/order, sections and untouched notes unchanged; operation `manual_edit`; old base refused "exit 7 `ws.service.stale`", nothing written
- [ ] T007 [US2] Register `core.mg2662_edit_sibling_intact` in tests/core/CMakeLists.txt

## Phase 5: User Story 3 - Existing oracles named (P2)

- [ ] T008 [US3] Name core.r6_studio_edit_ops, core.r6_studio_locks and cli.r6_studio_edit as the AC-3/AC-4 proofs in the header comment of tests/cli/studio/edit/studio_edit_core_check.cpp and in tests/core/CMakeLists.txt's comment

## Phase 6: Polish

- [ ] T009 Build mg_core_tests through the token, run quickstart.md's regex; plant each fault (studio path accepts the range edit; remove matched by content) and see the new tests fail, then revert
- [ ] T010 Delete RESUME.md; tick tasks

## Dependencies

T002 before T003-T007. US1 and US2 edit the same file: sequential. T009 after all.

## Implementation strategy

US1 then US2 in one file, then the named proofs.
