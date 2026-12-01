# Tasks: MG-567 Archive portability test

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/portable-import-helper.md
**Tests**: required (constitution V; first run recorded in .autonomy/evidence/MG-567/)

## Phase 1: Setup

- [X] T001 Register helper `fault_portable_import` (tests/tools/fault_portable_import.cpp, mg_workspace_qt only, include tests/support) and extra link/definitions for the globbed `test_fault_archive_portability` (mg_workspace_qt, MG_PORTABLE_IMPORT, RUN_SERIAL) in tests/fault_storage.cmake
- [X] T002 [P] Research note docs/round3/research/mg-567-archive-portability-test.md and source S925 in docs/research/sources.json and source-register.md (reuse S081)

## Phase 2: Foundational

- [X] T003 Qt-free canonical state helper tests/support/portable_canonical.h per contracts/portable-import-helper.md
- [X] T004 Helper process tests/tools/fault_portable_import.cpp per contracts/portable-import-helper.md

## Phase 3: User Story 1 - the whole song moves (P1)

- [X] T005 [US1] tests/qt/test_fault_archive_portability.cpp: build the song with a full life (versions, undo, named version, alternative, session, task, stored candidate, journal proposal), export, run the helper with another user-profile environment, working directory and a target with spaces and non-ASCII characters; canonical states byte-identical; imported song reads every version read-only
- [X] T006 [US1] Record the first run in .autonomy/evidence/MG-567/red-phase.log

## Phase 4: User Story 2 - no secret, no machine-bound key (P1)

- [X] T007 [US2] In the same test: a provider audit row and a transcript protected with the real DPAPI cipher containing fake key-like text; archive bytes contain none of the forbidden patterns (data-model.md); imported song has 0 transcript records; source unchanged with its transcript

## Phase 5: Polish

- [X] T008 Release build + targeted ctest (portability, archive, portable transcripts, history portability, persistence e2e); core-only build unaffected (test-only); evidence README in .autonomy/evidence/MG-567/
- [X] T009 `python -I scripts/research_check.py` and `ctest -R "^(governance|docs)\."`

## Dependencies

T001-T004 -> T005 -> T006 -> T007 -> T008/T009.

## Optional real validation (not automated)

Copy the archive to another computer or Windows account and open it in the studio (owner-only).
