# Tasks: Lane codes everywhere, --hook selectors, occurrences list (MG-3748)

**Input**: Design documents from `specs/3748-mg-3748-cli-lane-hook-selectors/`
**Tests**: requested by the acceptance criteria (AC-1..AC-3): one CLI test script.

## Phase 1: Setup

- [x] T001 Confirm the fixture sidecar facts used by the test (CLAV = "13 Clavinet", BASS track name, the single `clavEnd` placement and its bar) by exporting tests/fixtures/chart/funk-002.mgchart with `--occurrences`

## Phase 2: Foundational

- [x] T002 Declare `resolveSidecarLane(sidecar, lane)` (code or exact track name -> track name; refusal lists the sidecar's lane codes) and `selectHooks(sidecar, lead, items, barOf)` in include/midigenesis/mgl/occurrence_lock.h
- [x] T003 Implement both in src/mgl/occurrence_lock.cpp: parse the occurrence key into pattern and pass "(section, statement, position, repeat)"; items "logical id | NAME | NAME[K] | NAME[last] | A..B"; "K >= 1 and <= pass count"; "1 <= A <= B"; result sorted and unique; untraced rows never selected
- [x] T004 Add a CLI helper in src/cli/main.cpp that reads `--midi`, checks its SHA-256 against the sidecar's `midi_sha256` and returns midi_id -> 1-based onset bar

## Phase 3: User Story 1 - lane codes (P1)

- [x] T005 [US1] Resolve `--lead` through `resolveSidecarLane` in `cmdOccurrenceLock` (src/cli/main.cpp); an unknown lane exits 2 and writes nothing
- [x] T006 [US1] Update tests/cli/occurrence_lock.cmake: the "No such lane" lock now exits 2 (bad argument)

## Phase 4: User Story 2 - hook selectors (P1)

- [x] T007 [US2] Expand `--hook` items with `selectHooks` in `cmdOccurrenceLock`, accept `--midi`, map selector errors to exit 2 (src/cli/main.cpp; add `midi` and `lane` to the occurrences option table)

## Phase 5: User Story 3 - occurrences list (P2)

- [x] T008 [US3] Add `occurrences list --sidecar S [--lane L] [--midi M]` in src/cli/main.cpp: lines `logical_id<TAB>lane<TAB>NAME[K]<TAB>bar` in sidecar order (`-` when absent), last line `N notes`
- [x] T009 [US3] Document both forms in the usage text of src/cli/main.cpp

## Phase 6: Tests and polish

- [x] T010 Write tests/cli/occurrence_selectors.cmake (AC-1 code accepted by occurrences lock/list, chart-extract, chart-morph and preview --fit-parent --lane; code and name locks byte-identical; AC-2 `clavEnd[last]` equals the bar-range lock; AC-3 list --lane BASS only BASS rows with the right count and no stdout line over 4096 bytes; refusals exit 2 and write nothing) and register `cli.occurrence_selectors` in tests/cli/CMakeLists.txt
- [x] T011 Build `midigenesis` and run `ctest -R "cli\.(occurrence_selectors|occurrence_lock|midi_export_occurrences)"`

## Dependencies

T001 -> T002 -> T003 -> (T004, T005) -> T007 -> T008 -> T009 -> T010 -> T011. US1 and US2 share `cmdOccurrenceLock`, so they run in sequence; T006 [P] with T005.

## Implementation Strategy

MVP is US1 + US2 (the lock written from names the writer knows); US3 follows in the same branch.
