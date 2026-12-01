# Tasks: MG-380 Named versions

**Input**: specs/380-mg-380-named-versions/ (spec.md, plan.md, research.md, data-model.md, contracts/named-versions.md)
**Tests**: required (constitution V). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Register `core.workspace_named_versions_standalone` (workspace_named_versions_core_check, mg_core only, PASS "workspace_named_versions_check: OK") in tests/workspace_versions.cmake

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/workspace_named_versions_check.cpp: fixture (v1..v4 on main, v5 on a draft), oracle active list after each step, restart by reopening the store
- [X] T003 Build the target; record the red log in .autonomy/evidence/MG-380/red.log

## Phase 3: User Story 1 - bookmark with a name (P1)

- [X] T004 [US1] Declare kMaxVersionNameBytes (128), NamedVersion, normalizeVersionName and the service methods nameVersion, removeVersionName, namedVersions, findVersionName, snapshotNamed in include/midigenesis/workspace/service.h
- [X] T005 [US1] Implement nameVersion (person only; validate revision; re-read active set in the write transaction; append version.named with subject = workspace id and payload name/revision/envelope_hash/actor) in src/workspace/service.cpp
- [X] T006 [US1] Implement namedVersions (fold events from eventsFor(workspace id) in order), findVersionName (ASCII case-insensitive), snapshotNamed (recorded hash must equal the stored version's envelope hash, verified decode) in src/workspace/service.cpp
- [X] T007 [US1] Tests: names on head, older and draft versions; two names on one version; resolve after further edits and after restart equals recorded content

## Phase 4: User Story 2 - never silently changes meaning (P1)

- [X] T008 [US2] Implement removeVersionName (person only; ws.version.unknown; append version.unnamed) in src/workspace/service.cpp
- [X] T009 [US2] Tests: reuse of an active name (case and space variants) refused; remove then rename allowed and both events kept; removed name absent while its version remains

## Phase 5: User Story 3 - refusals (P2)

- [X] T010 [US3] normalizeVersionName: trim ASCII spaces, 1..128 bytes, valid UTF-8, no bytes < 0x20 or 0x7f -> ws.version.name
- [X] T011 [US3] Tests: invalid names (empty, spaces only, 129 bytes, control, invalid UTF-8), unknown version, agent/system caller, read-only store, failed save; nothing stored; damaged named content -> error (blob corruption hook)

## Phase 6: Polish

- [X] T012 [P] Qt slot namesAfterReopen in tests/workspace_qt/test_workspace_versions.cpp
- [X] T013 [P] Research note docs/round3/research/mg-380-named-versions.md; sources S655, S657 in sources.json, source-register.md, research-review.md
- [X] T014 Release build, targeted ctest, core build and ctest; governance checks; logs in .autonomy/evidence/MG-380/

## Dependencies

T001-T003 -> US1 -> US2 -> US3 -> Polish.

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001, FR-002 | T005, T006, T007, T012 |
| FR-003 | T006, T011 |
| FR-004 | T005, T009 |
| FR-005 | T008, T009 |
| FR-006 | T010, T011 |
| FR-007 | T005, T008, T011 |
| NFR-001/002 | T006, T014 |
