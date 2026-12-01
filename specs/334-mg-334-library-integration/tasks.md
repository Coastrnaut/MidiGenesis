# Tasks: MG-334 Library integration

**Input**: specs/334-mg-334-library-integration/ (plan.md, spec.md, contracts/library.md, data-model.md, research.md)
**Tests**: required (test-first, red log before implementation).

## Phase 1: Setup

- [X] T001 Register `core.workspace_library_standalone` (links only mg_core) in tests/workspace_import.cmake

## Phase 2: Foundational

- [X] T002 Declare the library API (WorkspaceSighting, UnreadableLocation, LibraryEntry with state "ok|missing|ambiguous", LibraryIndex, libraryToJson/FromJson with schema "mg.workspace.library/1", loadLibrary/saveLibrary, rebuildLibrary, resolveWorkspace, recordOpened, recentEntries, forgetEntry, sessionAttention, sightWorkspace) in include/midigenesis/workspace/library_index.h

## Phase 3: User Stories 1-2 - List and rebuild (P1)

- [X] T003 [US1] Write the Qt-free check: sightWorkspace counts ("versions" = distinct versions reachable from branch heads, first parents, <= 1000 per branch) on a memory workspace with two branches; rebuild groups by identity; recents by last opened; JSON roundtrip; missing entries kept with counts; lastOpened carried across rebuild; corrupt and missing library file errors; forget removes only the entry, in tests/core_standalone/workspace_library_check.cpp
- [X] T004 [US1] Record the red-phase log in .autonomy/evidence/MG-334/red.log
- [X] T005 [US1] Implement the model, JSON, load/save (atomic, no backup), rebuild, recents, forget and sightWorkspace in src/workspace/library_index.cpp

## Phase 4: User Story 3 - Resolution (P1)

- [X] T006 [US3] Add checks: found, moved (single new location; entry updated), ambiguous (copies; no choice), missing, unknown identity, old location holding another identity rejected, in tests/core_standalone/workspace_library_check.cpp
- [X] T007 [US3] Implement resolveWorkspace in src/workspace/library_index.cpp

## Phase 5: User Story 4 - Interrupted sessions (P2)

- [X] T008 [US4] Add checks: session record with a running task and with a staged proposal -> attention; finished record -> none; sightWorkspace reads the composer record from the checkpoint drafts, in tests/core_standalone/workspace_library_check.cpp
- [X] T009 [US4] Implement sessionAttention and its use in sightWorkspace in src/workspace/library_index.cpp

## Phase 6: Command line

- [X] T010 Add library tests to tests/workspace_qt/test_ws_cli.cpp: rebuild over two roots; opened + list --recent; delete and rebuild lists all; damaged library file reported then rebuilt; moved directory resolves; copied directory ambiguous; other workspace at the old path rejected; crash description marks interrupted; damaged workspace listed unreadable; missing root reported; SHA-256 of every workspace file unchanged
- [X] T011 Implement `midigenesis_ws library rebuild|list|resolve|opened|forget` with the bounded, non-following folder scan (depth 1..8 default 4, <= 10 000 directories per root) and probeLock crash diagnosis in src/cli_ws/ws_cli.cpp

## Phase 7: Polish

- [X] T012 [P] Document the library commands in docs/guides/workspace-cli.md
- [X] T013 [P] Research note docs/round3/research/mg-334-library-integration.md; source S593 registered; research checks
- [X] T014 Release build, targeted ctest, Qt-free core build and core ctest; logs in .autonomy/evidence/MG-334/

## Dependencies

T001-T002 -> US1/2 -> US3 -> US4 (same source file) -> command line -> polish.

## Parallel examples

T012 and T013 are independent of code.

## Implementation strategy

MVP = rebuild and list (US1/US2); then resolution, interrupted marks and the commands.

## Phase 8: Convergence

- [X] T015 Add a scan depth check (a workspace five levels below a root is not listed with the default depth 4 and is listed with --depth 6) in tests/workspace_qt/test_ws_cli.cpp per plan: scan bounds (partial)
