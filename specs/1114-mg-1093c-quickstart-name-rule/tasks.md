# Tasks: Quick-start folder names follow the shared device-name rule (MG-1093c)

**Input**: `specs/1114-mg-1093c-quickstart-name-rule/` (spec.md, plan.md, research.md, data-model.md,
contracts/quickstart-name-rule.md, quickstart.md)

**Tests**: requested (FR-005, constitution V test-first): the quick-start cases are written first.

## Phase 1: Setup

- [X] T001 Confirm the shared rule header include/midigenesis/core/file_names.h and src/core/file_names.cpp are present in the slot and in mg_core (src/CMakeLists.txt module list contains `core` and `composer`)

## Phase 2: Foundational

None (the shared rule exists from MG-1093b).

## Phase 3: User Story 1 - A proposed song folder is never a device name (P1)

Goal: `proposeFolderName` never returns a device name under the shared rule. Independent test: `core.composer_quickstart`.

- [X] T002 [US1] Add proposal cases to tests/core_standalone/composer_quickstart_check.cpp: `COM0`->`COM0 song`, `lpt0`->`lpt0 song`, `CONIN$`->`CONIN$ song`, `CONOUT$.mid`->`CONOUT$ song.mid`, `conin$ .mid`->`conin$  song.mid` (stem keeps its trailing space; the result is not a device name and passes checkLocation under `C:\Music`), and keep `COM¹ song`, `CON song`, `NUL song.txt`, `Console` unchanged
- [X] T003 [US1] In src/composer/quickstart.cpp include "midigenesis/core/file_names.h", delete `reservedDeviceName` and call `mg::isReservedDeviceName` in `proposeFolderName` (repair unchanged: stem + " song" + ext, cut to kMaxFolderChars code points)

## Phase 4: User Story 2 - A typed folder or location that is a device name is refused (P1)

Goal: `checkLocation` reports `composer.location.reserved` for the new forms. Independent test: `core.composer_quickstart`.

- [X] T004 [US2] Add location cases to tests/core_standalone/composer_quickstart_check.cpp: folders `COM0`, `LPT0`, `CONIN$`, `conout$ .txt` under `C:\Music` and locations `C:\COM0\x`, `C:\Music\CONIN$` with folder `Song` give `composer.location.reserved`; folders `COM10`, `CONIN`, `CONOUT$x`, `Console` give no reserved problem
- [X] T005 [US2] In src/composer/quickstart.cpp call `mg::isReservedDeviceName` for the folder-name check and the parent-component loop of `checkLocation` (drive part still skipped; messages and codes unchanged)

## Phase 5: Polish

- [X] T006 Build Release through the build token and run `core.composer_quickstart`, the `core.r8_reliability_paths_*` cases (regex `^core\.r8_reliability_paths`) and `^(governance|docs)\.` through the test token; record results in specs/1114-mg-1093c-quickstart-name-rule/evidence/targeted-tests.md
- [X] T007 Confirm `git grep -n reservedDeviceName -- src include` has no hit in src/composer/ (SC-004)

## Dependencies

T001 -> T002 -> T003; T004 -> T005 (same file as T003, so after it) -> T006 -> T007. No [P] tasks: T002/T004 and
T003/T005 share files.

## Implementation strategy

MVP is US1 + US2 together (one file each); test cases first (T002, T004 fail on the old list for COM0/CONIN$), then the
call-site change, then the targeted run.
