# Tasks: MG-1615 a long Unicode title gives a valid song folder

**CTest regex**: `^backlog\.cap_0224\.ac01_unicode_title_valid_folder$`
**Area regex**: `^(backlog\.cap_0224|core\.composer_)` plus `ctest --preset agent-ninja-product` (tests/ and CMake files change). The CI
Linux and macOS jobs run the same test, which is the "every platform" evidence.

**Planted faults** (local, uncommitted, reverted before any commit; each must make the test fail):
- `planted-no-byte-cap` (ledger fail text 1): remove the `mg::cutUtf8(s, kMaxFolderBytes)` line -> 4-byte titles give names over 128 bytes;
  the byte assertion fails (and creation fails on Linux and macOS).
- `planted-split-character`: replace `mg::cutUtf8` with `s.substr(0, kMaxFolderBytes)` -> the result is not valid UTF-8 and the validity
  assertion fails.
- `planted-title-is-folder` (ledger fail text 2): in the test helper's song creation, pass the folder name as the title -> the title check
  fails. (A test-side plant: it proves the check compares against the full title, not the folder.)
- `planted-suffix-overflow`: in the reserved-name branch drop the second cut -> a long title starting "CON." gives more than 128 bytes.

## Phase 1: Setup

- [x] T001 Merge main into the slot branch; build Release with the build token

## Phase 2: User Story 1 - Any title makes a song folder (P1)

**Independent test**: six long Unicode titles each give a folder that is created and found, and each song keeps its full title.

- [x] T002 [US1] include/midigenesis/composer/quickstart.h: add `inline constexpr std::size_t kMaxFolderBytes = 128;` with a comment "MG-1615: bytes of a proposed folder name; Linux and macOS allow 255 per name"
- [x] T003 [US1] src/composer/quickstart.cpp `proposeFolderName` (124-138): after `s = trimNameEnds(truncateChars(s, kMaxFolderChars));` add `s = trimNameEnds(mg::cutUtf8(s, kMaxFolderBytes));` (include "midigenesis/core/file_names.h"); in the reserved branch cut the stem to `kMaxFolderBytes - (" song" + ext).size()` bytes with `mg::cutUtf8` before joining, then apply the 80-character cut as today
- [x] T004 [US1] Create tests/core_standalone/unicode_title_folder_check.cpp (header comment "MG-1615 backlog.cap_0224.ac01_unicode_title_valid_folder"; `mg_test_main.h`): build the six titles of SC-001 (about 256 bytes each: Greek, Japanese, Arabic, Devanagari, emoji, Latin letters with combining accents) plus "CON." + 250 bytes of emoji; for each: `f = proposeFolderName(t)`; assert `f.size() <= 128`, `mgl::isValidUtf8(f)`, no reserved character, not ending in space or period, `!mg::isReservedDeviceName(f)`; also `f + " 99"` at most 131 bytes; create `tempRoot / pathFromUtf8(f)` (`tempRoot` = `std::filesystem::temp_directory_path() / "mg1615-unicode-<random 8 hex>"`, created
  first and removed with `remove_all` at the end, also on failure) with `std::filesystem::create_directory`, assert it succeeds and `exists` finds it by the same name; remove it
- [x] T005 [US1] In the same file: for each title create `ws::WorkspaceService::create(store, t)` on a `MemoryWorkspaceStore` and assert `info().title == t` byte for byte and `!= f`; assert `proposeFolderName("CON." + 31 emoji)` is at most 128 bytes and ends in " song" + the cut extension (FR-003 exception); assert three short titles from composer_quickstart_check (`"Morning song"`, `"CON"`, `"NUL.txt"`) give the same names as today; print `unicode_title_folder_check: OK`
- [x] T006 [US1] tests/composer.cmake: after the MG-448 block add a comment "# MG-1615 (CAP-0224 AC-1): ...", `mg_test_program(mg_core_tests unicode_title_folder_check core_standalone/unicode_title_folder_check.cpp)`, `target_link_libraries(unicode_title_folder_check PRIVATE mg_core)`, `mg_apply_flags(unicode_title_folder_check)`, `add_test(NAME backlog.cap_0224.ac01_unicode_title_valid_folder COMMAND mg_core_tests unicode_title_folder_check)`, `set_tests_properties(... PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "unicode_title_folder_check: OK")`

## Phase 3: Polish

- [x] T007 (decision 494: planted runs not made) Run the CTest regex, the area regex and `ctest --preset agent-ninja-product` through the test token; apply each planted fault, confirm the test fails, revert
- [x] T008 Report (note the Linux and macOS CI jobs as the cross-platform run)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008. T004-T006 may be written beside T002-T003 [same story, different files].

## Strategy

MVP is US1 (the whole feature). About 1.5 h; no split. Qt-free; offline; no provider, spend or metric rows; stored songs and folders untouched.
