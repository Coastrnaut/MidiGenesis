# Tasks: Clean refusal of very large imports (MG-2445)

**Input**: Design documents from `specs/2445-mg-2445-extends-mg-333-legacy-import/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/import-too-large.md, quickstart.md

**Tests**: requested by the spec (FR-006, test `backlog.r8_172.ac01`).

## Phase 1: Setup

- [X] T001 Document the new error `ws.import.too_large` (project file over `kMaxProjectFileBytes`, or a stored song over `kMaxBlobBytes`, any format; one sentence naming the limit, no path) in the error list of `readLegacy` in include/midigenesis/workspace/legacy_import.h

## Phase 2: Foundational

- [X] T002 Map `ws.import.too_large` to `kExitValidation` (exit 5, "no new exit code") in `exitCodeFor` in src/cli/studio/studio_core.cpp

## Phase 3: User Story 1 - project file over the limit (P1)

**Goal**: a project file over 256 MiB is refused with `ws.import.too_large`, exit 5, a path-free sentence, no target.
**Independent Test**: `backlog.r8_172.ac01` part (1).

- [X] T003 [US1] In `readLegacy` (LegacyFormat::Project) in src/workspace/legacy_import.cpp, turn the reader's `io.too_large` into `ws.import.too_large` with "The project file is larger than 256 MiB, the most a project file may hold; nothing was imported." (limit computed from `kMaxProjectFileBytes`)
- [X] T004 [US1] Test part (1) in tests/workspace_qt/mg2445_large_import.cpp: a header line extended past 256 MiB (never parsed, removed at once) is refused with code, exit 5, "larger than 256 MiB", "nothing was imported", no path, no target (new target, `--json` target, and an existing empty target stays empty), source unchanged

## Phase 4: User Story 2 - stored song over the limit (P2)

**Goal**: any source whose stored song is over 64 MiB is refused before the target is created.
**Independent Test**: `backlog.r8_172.ac01` part (2).

- [X] T005 [US2] In `finish` in src/workspace/legacy_import.cpp (shared by every format), compare the stored score text (reused for the score hash) with `kMaxBlobBytes` and refuse with `ws.import.too_large` and "The song is larger than 64 MiB once stored, the most one song may hold; nothing was imported."
- [X] T006 [US2] Test part (2) in tests/workspace_qt/mg2445_large_import.cpp: a project under 256 MiB whose song is over 64 MiB stored (long motif ids, under the element limit) is refused the same way, with and without `--json`, an existing empty target, and with a `--journal` file that stays unchanged

## Phase 5: Unchanged imports and registration

- [X] T007 Test parts (3) and (4) in tests/workspace_qt/mg2445_large_import.cpp: a 50000-note project and a small project import with exit 0 and the stored song equal to the reader's song (FR-005)
- [X] T008 Register `mg2445_large_import` and test `backlog.r8_172.ac01` (PASS_REGULAR_EXPRESSION "mg2445_large_import ac01: OK", RUN_SERIAL, TIMEOUT 600, offscreen) in tests/qt/CMakeLists.txt; add the reviewed honesty entry in tests/r6/end_user_paths/honesty-reasons.json and a core-step-dropped row if the core filter drops it

## Phase 6: Polish

- [X] T009 Build `mg_qt_tests`, run `^backlog\.r8_172\.` and the governance checks `^governance\.(interface_index|r6_test_honesty)$`; plant the MG-333 revert (pass-through of `io.too_large`, and separately drop the stored-song check) and record that ac01 fails for each

## Dependencies

T001 -> T002 -> (US1: T003 -> T004) and (US2: T005 -> T006) -> T007 -> T008 -> T009. US1 and US2 touch the same two files, so they run in sequence.

## Parallel opportunities

None worth splitting: two source files and one test file.

## Implementation strategy

MVP is US1 (the acceptance names a "very large project"); US2 closes the second limit on the same path.

## Implementation notes (speckit-implement, 2026-12-22)

- T001, T003, T005, T007: the G028 code was checked against these tasks and kept unchanged (messages, limit values and
  the check in the shared `finish` step match).
- T002: added (the G028 code fell through to the I/O exit 3); T004/T006 now expect exit 5.
- T008: registration kept; no honesty entry needed (the `mg_qt_tests` program key is already covered) and no
  core-step row (tests/qt is not in the Qt-free core build).
- T009: `backlog.r8_172.ac01` passed (16 s). Planted faults, each caught (test failed): (a) the MG-333 pass-through of
  `io.too_large` restored; (b) the stored-song check removed; (c) the exit mapping removed.
