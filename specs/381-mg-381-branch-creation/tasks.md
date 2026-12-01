# Tasks: MG-381 Branch creation

**Input**: specs/381-mg-381-branch-creation/ (spec.md, plan.md, research.md, data-model.md, contracts/branch-creation.md)
**Tests**: required (constitution V). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Register `core.workspace_branch_creation_standalone` (workspace_branch_creation_core_check, mg_core only, PASS "workspace_branch_creation_check: OK") in tests/workspace_versions.cmake

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/workspace_branch_creation_check.cpp: world capture (heads, histories, undo states, names, blob stats) before/after; cases from version id, empty start, named version, branch head
- [X] T003 Build the target; record the red log in .autonomy/evidence/MG-381/red.log

## Phase 3: User Story 1 - alternative from any earlier version (P1)

- [X] T004 [US1] Declare createBranchFromVersion and private branchAt in include/midigenesis/workspace/service.h
- [X] T005 [US1] Implement branchAt in src/workspace/service.cpp: one transaction; resolve source (revision id or branch head); verify source content (loadEnvelope); insert the branch (head = fork point = source); append branch.created with from, envelope_hash and source {branch, token} or {version_name}
- [X] T006 [US1] createBranch delegates to branchAt; createBranchFromVersion resolves the name (findVersionName) and refuses a mismatching recorded content identity (ws.version.content)
- [X] T007 [US1] Tests: each source kind; alternative content equals source; empty undo stacks; creation record fields; editing the alternative leaves the source untouched; alternatives of alternatives; graph intact

## Phase 4: User Story 2 - shared content (P1)

- [X] T008 [US2] Tests: blob count and bytes unchanged by every creation; verifyAll empty; new content appears only after editing the alternative

## Phase 5: User Story 3 - refusals (P2)

- [X] T009 [US3] Branch names unique ignoring ASCII case ("1..128 bytes without control characters") in src/workspace/service.cpp
- [X] T010 [US3] Tests: case-variant duplicate, existing main name, empty/long/control names, kind main, unknown revision/branch/name, forged named version, damaged source content, read-only, failed save; world unchanged and no branch added

## Phase 6: Polish

- [X] T011 [P] Qt slot branchFromRetainedRevision in tests/workspace_qt/test_workspace_versions.cpp (SQLite: heads unchanged across reopen, alternative from an older version and from a named version)
- [X] T012 [P] Edit-path inventory row for createBranchFromVersion in docs/round3/architecture/edit-paths.md
- [X] T013 [P] Research note docs/round3/research/mg-381-branch-creation.md; source S656 in sources.json, source-register.md, research-review.md
- [X] T014 Release build, targeted ctest, core build and ctest, governance checks; logs in .autonomy/evidence/MG-381/

## Dependencies

T001-T003 -> US1 -> US2 -> US3 -> Polish.

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001 | T005, T006, T007, T011 |
| FR-002, FR-004 | T005, T007, T008 |
| FR-003 | T005, T007, T010 |
| FR-005 | T005, T007 |
| FR-006 | T009, T010 |
| FR-007 | T007 |
| NFR-001 | T014 |
