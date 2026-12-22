# Tasks: Batch export keeps each take's origin and index (MG-2321)

**Input**: specs/2321-mg-2321-extends-mg-105-batch-export-and-library/ (spec, plan, data-model, contracts/batch-outcome.md)
**Tests**: requested (test-first): `backlog.r8_048.ac01` (new), regression `test_playback_library`.

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2321-mg-2321-extends-mg-105-batch-export-and-library/

## Phase 2: Foundational

- [X] T002 Add to `BatchOutcome` in include/midigenesis/qt/library.h: `int takeIndex = -1; QString originName; qint64 originSeed = 0;` ("0-based position of the item; -1 only for a default-constructed outcome") with a comment naming MG-2321

## Phase 3: User Story 1 - each take names its index and origin (P1)

**Independent test**: slot `takeIndexAndOrigin` of tests/qt/test_mg2321_batch_take_origin.cpp.

- [X] T003 [US1] Test first: new QtTest tests/qt/test_mg2321_batch_take_origin.cpp, slot `takeIndexAndOrigin`: six takes (two named "song 0", one "a,b", one "../../escape") exported with 3 in parallel; for every i outcome i has takeIndex i, originName == items[i].name, originSeed == items[i].request.seed; library tags `take:<i>` and `origin:<name, commas as _>`; tag search `take:3` returns exactly one entry; a cancelled batch still names index and origin and none is done
- [X] T004 [US1] Set takeIndex/originName/originSeed for every item before any refusal, and add tags `take:<i>`, `origin:<name with ',' replaced by '_'>` to the LibraryEntry in runBatchExport, src/qt/library.cpp
- [X] T005 [US1] Register CTest alias `backlog.r8_048.ac01` (COMMAND mg_qt_tests test_mg2321_batch_take_origin, offscreen environment, TIMEOUT 300) in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - origin-identical export (P1)

- [X] T006 [US2] Test: slot `originIdenticalExport` in tests/qt/test_mg2321_batch_take_origin.cpp: each successful take's full_composition.mid SHA-256 equals that of exportBundle(composeSong(request), &request, ..., same options) in another folder

## Phase 5: Polish

- [X] T007 Re-run `cmake --preset windows-msvc-ninja` (new file in the glob), build mg_qt_tests through the token, run `ctest -R "^(backlog[.]r8_048[.]ac01|test_mg2321_batch_take_origin|test_playback_library|governance[.](interface_index|r6_test_honesty))$"`; planted revert: note in the test that MG-105 code fails at the first takeIndex comparison
- [X] T008 Add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the new tests are in the core build (Qt tests are not); remove RESUME.md

## Dependencies

T002 before T003-T006; T003 before T004; T005 with T003; T007 after all.

## Parallel opportunities

None of substance (one header, one source, one test file).

## Implementation strategy

MVP = US1; US2 adds the byte comparison to the same test file.

Run 2026-12-22: backlog.r8_048.ac01, test_mg2321_batch_take_origin and test_playback_library pass; Qt tests are not in the core build, so no core-step-dropped rows.
