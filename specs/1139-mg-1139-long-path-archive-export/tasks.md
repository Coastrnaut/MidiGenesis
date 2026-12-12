# Tasks: MG-1139 Long-path archive export

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [contracts/archive-export.md](contracts/archive-export.md)

## Phase 1: Setup

- [x] T001 Read exportArchive staging, verify and cleanup paths in src/workspace/archive.cpp and the extract limit in src/workspace/archive_container.cpp; note the deepest staging file names (research R1)

## Phase 2: Foundational

- [x] T002 Add an internal helper in src/workspace/archive.cpp that returns the deepest staging suffix length for a request (renders flag, longest asset name, snapshot files; research R3) and a chooser that keeps `<folder>/.mgarchive-staging-XXXXXXXX` unless, on Windows, absolute(staging) + suffix >= 259 and the system temporary folder fits

## Phase 3: User Story 1 - Export from a deep folder (P1)

**Independent test**: longFolderExport passes with a folder of 200+ characters.

- [x] T003 [US1] Test first: add slot `longFolderExport` to tests/workspace_qt/test_workspace_archive.cpp (folder of >= 200 characters, renders and one asset, export then inspect; assert success, manifest entries, no `.mgarchive-staging-*` left beside the target or in the temporary folder)
- [x] T004 [US1] Use the chooser in exportArchive (src/workspace/archive.cpp); keep the partial file and the target beside the target (short partial name `.mga-XXXXXXXX` when the usual one would reach 259 characters, research R4); cleanup unchanged on all paths
- [x] T005 [US1] Build and run test_workspace_archive and core.workspace_archive_standalone through the token wrapper

## Phase 4: User Story 2 - Short paths unchanged (P1)

- [x] T006 [US2] Run the existing archive tests (test_workspace_archive other slots, archive fault and parity tests) unchanged; no expectation edits
- [x] T007 [US2] Run `cli.r6_studio_client_cli_parity` shards (e057) in this slot

## Phase 5: Polish

- [x] T008 Update the comment in tests/r6/operator/client/client_parity.cmake (short names were a workaround; the export now handles long folders) only if wording is wrong; tick tasks and commit

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006/T007 after T004; T008 last. MVP: US1.
