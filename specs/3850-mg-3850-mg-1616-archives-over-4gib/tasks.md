# Tasks: Portable archives over 4 GiB (MG-3850)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/archive-limits.md, quickstart.md
**Tests**: requested (FR-005 to FR-007).

## Phase 1: Setup

- [X] T001 Add `kPortableArchiveMaxBytes = 64 GiB` and make it the default of ContainerWriteOptions.maxBytes and ContainerLimits.maxArchiveBytes (comments updated: slice-1 FR-005 reversed by MG-3850) in include/midigenesis/workspace/archive_container.h

## Phase 2: Foundational

- [X] T002 Make kPortableArchiveMaxBytes the default of ImportLimits.maxArchiveBytes and ImportLimits.maxTotalBytes; leave maxSnapshotBytes, maxAssetBytes, maxEntries, maxNameBytes, maxManifestBytes and maxRatio unchanged, in include/midigenesis/workspace/archive_import.h
- [X] T003 Change the too_large message to "the archive would exceed 64 GiB" for the default cap in src/workspace/archive_container.cpp

## Phase 3: User Story 3 - planted 32-bit fields (P1)

- [X] T004 [US3] Reader rule: a ZIP64 extra field's data length must equal 8 x the marked fields (central: three; local: two sizes), else ws.archive.format "an entry's 32-bit fields do not match its ZIP64 record", in src/workspace/archive_container.cpp
- [X] T005 [US3] Add planted cases (32-bit size field and 32-bit position field given a real value) to the planted mode of tests/core_standalone/archive_zip64_check.cpp

## Phase 4: User Story 1 - export and import past 4 GiB (P1)

- [X] T006 [US1] Update the large mode: the default writer writes the container past 4 GiB, a cap of 4 GiB - 1 still refuses, the default reader reads it, a lowered limit still refuses, in tests/core_standalone/archive_zip64_check.cpp
- [X] T007 [US1] Write tests/workspace_qt/test_workspace_archive_large.cpp: versions on two branches, five assets from one 0.9 GiB source, default export (> 4 GiB, raw 32-bit fields of entries past 4 GiB are 0xFFFFFFFF), source removed, default import, revisions/branches/blob digest/workspace id and asset SHA-256 compared

## Phase 5: User Story 2 - disk guard (P1)

- [X] T008 [US2] In the same test: measure free space before any write, skip with "skipped: <free> GiB free in <dir>, needs 14 GiB" when short, print free space before and after, remove every file in cleanupTestCase and require the folder gone (SC-005), in tests/workspace_qt/test_workspace_archive_large.cpp
- [X] T009 [US2] Register test_workspace_archive_large (label full via tests/gate_scope.cmake MG_GATE_FULL_TESTS, RUN_SERIAL, TIMEOUT 3600) in tests/workspace_saving.cmake

## Phase 6: Polish

- [X] T010 Update the archive-limit wording in docs/guides (where 4 GiB is stated as the archive limit) if any
- [X] T011 Build mg_core_tests and mg_qt_tests; run `ctest -R "^(core\.archive_|core\.workspace_archive|test_workspace_archive)"` and the large tests once with --timeout 3600; record results and free space in research.md

## Dependencies

T001-T003 first; US3 (T004-T005) and US1 (T006-T007) then US2 (T008-T009); T010-T011 last.

## Parallel examples

T005 and T007 touch different files.

## Implementation strategy

MVP: the raised limits plus the planted check (every run); then the real round trip in the full set.
