# Tasks: MG-355 Portable transcript option

**Input**: `specs/355-mg-355-portable-transcript-option/`.
**Tests**: test-first: red-phase log under `.autonomy/evidence/MG-355/` before implementation.

## Phase 1: Setup

- [X] T001 Record the base commit in `.autonomy/evidence/MG-355/source-revision.txt`

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/workspace_qt/test_workspace_portable_transcripts.cpp` (default export without transcripts; import opens without a cipher; protected export with identical ciphertext, no plaintext, different key refused, original key opens) and register it RUN_SERIAL in `tests/workspace_saving.cmake`
- [X] T003 Update the KeepProtected expectations in `tests/core_standalone/workspace_archive_check.cpp` (accepted past the policy check) and remove the refusal row in `tests/workspace_qt/test_workspace_archive.cpp`; build; save the failing run as `.autonomy/evidence/MG-355/red-phase.log`

## Phase 3: User Story 1 - excluded by default (P1)

- [X] T004 [US1] Keep `ArchiveTranscripts::Excluded` the default in `include/midigenesis/workspace/archive.h` and the studio export (`src/gui/document.cpp` unchanged)

## Phase 4: User Story 2 - keep protected (P2)

- [X] T005 [US2] Accept `KeepProtected` in `src/workspace/archive.cpp`: `includeTranscripts = true`, manifest `protected`; no cipher anywhere

## Phase 5: User Story 3 - deferred design (P3)

- [X] T006 [US3] Write `docs/round3/research/mg-355-portable-transcripts.md` (design criteria, options, owner approval) with sources S454 (reused) and S774 (new) in the registers and review inventory

## Phase 6: Polish

- [X] T007 Release build, targeted ctest, core build and core ctest (-j 16); evidence README
- [X] T008 Commit the feature

## Requirement mapping

| Requirement | Tasks / tests |
|---|---|
| FR-001, SC-001 | T004; defaultExcluded |
| FR-002, FR-003, SC-003 | T005; protectedKeepsCiphertextOnly |
| FR-004, FR-005, SC-002 | importedSongOpensWithoutKeys, otherKeyRefused |
| FR-006 | studio export unchanged (test_studio_backup) |
| FR-007 | T006 |

## Optional real validation (separate, not claimed)

- Real DPAPI ciphertext moved to a second Windows machine or account.
