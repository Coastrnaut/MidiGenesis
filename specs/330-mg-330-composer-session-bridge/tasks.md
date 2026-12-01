# Tasks: MG-330 Composer session bridge

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/session-service.md, quickstart.md
**Tests**: required (constitution V; SC-001..SC-003)

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-330-composer-session-bridge.md and register S524 in docs/research/sources.json and docs/research/source-register.md; run `python -I scripts/research_check.py`

## Phase 2: Foundational

- [X] T002 Declare the session record API in include/midigenesis/workspace/session_record.h ("tasks <= 64, proposals <= 64"; text fields bounded as in data-model.md) and `CompositionState::pendingResult(id)` (read only) in include/midigenesis/orchestration/state.h
- [X] T003 Write tests/core_standalone/workspace_session_record_check.cpp (round trip, bounds, schema/field refusal, markInterrupted, pendingResult equals the snapshot approve installs) and register `core.workspace_session_record_standalone` in tests/workspace_bridges.cmake; red build log in .autonomy/evidence/MG-330/red.log

## Phase 3: User Story 1 - closing the panel loses nothing (P1)

- [X] T004 [US1] Implement src/workspace/session_record.cpp and `pendingResult` in src/orchestration/state.cpp
- [X] T005 [US1] Write tests/gui/test_session_workspace.cpp panelRecreationKeepsSession (panel destroyed during a run, new panel shows the same proposals, approval works)
- [X] T006 [US1] Split src/gui/composer_session.h/.cpp into ComposerSessionService (state, coordinator, run, provider, consent, status, base token) and the ComposerSessionPanel view (both constructors, unchanged public API and object names)
- [X] T007 [US1] MainWindow owns the service and destroys it before the consent store (separate MG-330 lines) in src/gui/mainwindow.h/.cpp

## Phase 4: User Story 2 - reopening keeps the session (P1)

- [X] T008 [US2] Tests in tests/gui/test_session_workspace.cpp: reopenRestoresAndApprovesExactly (no provider asked, hash-exact approval), restoredProposalStaleAfterEdit
- [X] T009 [US2] `persist()` (staged candidates via saveCandidate agent `composer`, record in the `composer.session` draft) and `restoreFromWorkspace()` (markInterrupted, offline) in src/gui/composer_session.cpp; `StudioDocument::acceptStoredCandidate` in src/gui/document.h/.cpp
- [X] T010 [US2] Call `restoreFromWorkspace()` after attaching in the MG-327 block of src/gui/mainwindow.cpp

## Phase 5: User Story 3 - existing behaviour unchanged (P2)

- [X] T011 [US3] Run test_composer_session, test_document_workspace, test_studio, test_provider_entrypoints, ux inventory/capability unchanged

## Phase 6: Polish

- [X] T012 Release build, targeted ctest, core-only build/test, access and research checks; logs in .autonomy/evidence/MG-330/
- [X] T013 Update the composer session row of docs/round3/adr/0001-workspace.md with MG-330

## Dependencies

T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013.

## MVP

User Story 1 (service ownership) is shippable alone; User Story 2 adds durability.

## Phase 7: Convergence

- [X] T014 Ask the person before a new session replaces a restored session that still has open proposals (panel confirmation with an injectable prompter; refusing keeps the restored session; stored candidates are never deleted) in src/gui/composer_session.h/.cpp and cover it in tests/gui/test_session_workspace.cpp per Edge Cases (partial)
