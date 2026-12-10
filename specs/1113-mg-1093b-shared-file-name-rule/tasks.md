# Tasks: One shared file-name rule for export and import (MG-1093b)

**Input**: `specs/1113-mg-1093b-shared-file-name-rule/` (spec, plan, research, data-model, contracts/file-name-rule.md)

**Tests**: required (FR-006, FR-010, SC-001..SC-005); names only, links in the case's own TEMP folder.

## Phase 1: Setup

- [ ] T001 Turn MG-1093's FINDING checks for findings 1-4 into expectations in `tests/reliability/paths/rel_paths.cpp` (`pathsDeviceNames`: every row's export result is not a device name under FR-001 and imports again; the new forms are refused by the import rule; `pathsUnicodeCut`: valid UTF-8; `pathsLinks`: the dangling row is outside) so they fail before the change

## Phase 2: Foundational

- [ ] T002 Add the shared Qt-free rule `include/midigenesis/core/file_names.h` and `src/core/file_names.cpp`: `isReservedDeviceName(component)` ("part before the first `.`, trailing spaces removed, ASCII case ignored"; set `CON PRN AUX NUL COM0-9 LPT0-9 COM¹²³ LPT¹²³ CONIN$ CONOUT$`, superscripts as C2 B9/B2/B3) and `cutUtf8(text, maxBytes)` (longest prefix ending at a whole character); re-run `cmake --preset windows-msvc-ninja` for the new source

## Phase 3: User Story 1 - exported names import again (P1)

- [ ] T003 [US1] `exporter::safeFileName` in `src/export/package.cpp`: replace DEL and invalid UTF-8 bytes with `_` (FR-005), use `isReservedDeviceName` for the `_` prefix (FR-002)
- [ ] T004 [US1] `deviceName` in `src/workspace/archive_import.cpp` delegates to `isReservedDeviceName` (adds CONIN$/CONOUT$, FR-003); update the header comment of `validateArchiveEntryName` in `include/midigenesis/workspace/archive_import.h` to list the forms (MG-1093 finding 5)
- [ ] T005 [US1] New reliability case `paths_round_trip` in `tests/reliability/paths/rel_paths.cpp` and `tests/reliability/CMakeLists.txt`: every device form in three letter cases, every MG-1093 finding input, the 7 long names, the edge cases (DEL, invalid UTF-8, `aux   .mid`, `CLOCK$`, empty): export then import, all accepted, none a device name; prints the count (at least 150)

## Phase 4: User Story 2 - whole-character cut (P1)

- [ ] T006 [US2] `safeFileName` cuts with `cutUtf8(s, 100)` and trims trailing `_ . space` again before the device test (FR-004); expectations for `a` + 49 two-byte characters (99 bytes) and 3 + 24 x 4 bytes in `pathsUnicodeCut`

## Phase 5: User Story 3 - dangling link outside (P2)

- [ ] T007 [US3] `mg::isInsideDir` in `include/midigenesis/core/paths.h`: walk the target's components below the folder; a component that is a link whose chain (at most 40 links) ends at a missing path, or a longer chain, gives outside (FR-007); other answers unchanged (FR-008)

## Phase 6: Polish

- [ ] T008 Build `mg_core_tests` and `mg_qt_tests`; run `^core\.r8_reliability_paths_`, `^test_export$`, archive and campaign tests, `^(governance|docs)\.` through the test token; record results and the user-visible change list check in `specs/1113-mg-1093b-shared-file-name-rule/evidence/targeted-tests.md`

## Dependencies

T001 first; T002 before T003-T007; T003, T006 same file (sequential); T004, T007 independent of each other; T005 after T003, T004, T006; T008 last.

## Implementation Strategy

MVP: T001-T005. Then T006, T007, T008.
