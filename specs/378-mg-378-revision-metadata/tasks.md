# Tasks: MG-378 Revision metadata

**Input**: specs/378-mg-378-revision-metadata/ (spec.md, plan.md, research.md, data-model.md, contracts/revision-metadata.md)
**Tests**: required (constitution V). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Register core test `core.workspace_revision_metadata_standalone` (workspace_revision_metadata_core_check, mg_core only, PASS_REGULAR_EXPRESSION "workspace_revision_metadata_check: OK") in tests/workspace_versions.cmake

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/workspace_revision_metadata_check.cpp against contracts/revision-metadata.md: all-operations fixture (create, manual_edit, lock_change, constraints, mgl_compile, restore, undo, redo, draft agent_patch with provider, approval with provider source, merge) and its oracle table
- [X] T003 Build the target and record the red-phase log in .autonomy/evidence/MG-378/red.log

## Phase 3: User Story 1 - who and what produced every version (P1)

- [X] T004 [US1] Declare ProviderRef, validateProviderRef, RevisionMetadata, ChangeRequest::provider and ChangeRequest::restoreTarget, WorkspaceService::revisionMetadata in include/midigenesis/workspace/service.h
- [X] T005 [US1] Extend the revision.committed payload in WorkspaceService::commit (src/workspace/service.cpp): "meta": 1, author_type, role, base_revision, base_hash, result_hash, merge_parents, target (restore kinds), provider object or null
- [X] T006 [US1] restore() sets ChangeRequest::restoreTarget; commit refuses restoreTarget with a non-restore kind or content differing from the target (ws.service.restore) in src/workspace/service.cpp
- [X] T007 [US1] Implement revisionMetadata: revision + parent + eventsFor(subject); root -> operation "create"; payload without "meta" -> derived (recorded = false) in src/workspace/service.cpp
- [X] T008 [US1] Tests: oracle table equality for every fixture version; every RevisionGraph node attributable (author type and operation known) in tests/core_standalone/workspace_revision_metadata_check.cpp

## Phase 4: User Story 2 - metadata cannot drift (P1)

- [X] T009 [US2] Cross-check recorded payload against the record (actor == author, branch, base_revision == parents[0], base_hash == parent envelope hash, result_hash == envelopeHash, merge_parents == parents[1..]) -> ws.service.metadata in src/workspace/service.cpp
- [X] T010 [US2] Tests: a failed commit leaves neither version nor event; a hand-appended conflicting revision.committed event for an existing version is reported (ws.service.metadata); legacy-shaped payload (no "meta") reads as derived

## Phase 5: User Story 3 - only safe provider details (P2)

- [X] T011 [US3] validateProviderRef: profile 1..64 of [A-Za-z0-9._:-]; model 1..128 printable ASCII without space, '@' or backslash; neither starting with "sk-" (case-insensitive) -> ws.service.provider; allowed only for agent_patch and approval (checked in prepare, so stage and commit agree) in src/workspace/service.cpp
- [X] T012 [US3] Tests: provider on manual_edit refused; empty/long/control/space/@/key-like values refused; head unchanged; sentinel prompt text never present in any stored event payload

## Phase 6: Polish

- [X] T013 [P] Qt slot metadataAfterReopen in tests/workspace_qt/test_workspace_versions.cpp (SQLite, provider metadata survives reopen)
- [X] T014 [P] Research note docs/round3/research/mg-378-revision-metadata.md; source S653 in docs/research/sources.json, source-register.md and research-review.md inventory
- [X] T015 Release build, targeted ctest (revision_metadata, revision_graph, test_workspace_versions, workspace_service, document/plan/workbench bridges, ws_cli, governance.architecture/edit_paths), core-only build and ctest; logs and source-revision.txt in .autonomy/evidence/MG-378/

Optional real validation: none (no UI, no provider call; provider labels in tests are fixtures, not real model use).

## Dependencies

T001-T003 -> US1 (T004-T008) -> US2 (T009-T010) -> US3 (T011-T012) -> Polish. T013/T014 are independent of each other.

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001 | T005, T006, T008 |
| FR-002 | T007, T008, T010 |
| FR-003 | T009, T010 |
| FR-004 | T011, T012 |
| FR-005, SC-004 | T012 |
| FR-006 | T015 |
| NFR-001/002 | T007, T015 |

## Implementation strategy

MVP = US1 + US2; US3 is validation on the same path.
