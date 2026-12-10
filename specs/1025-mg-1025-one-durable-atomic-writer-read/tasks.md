# Tasks: One durable atomic writer, one reader and shared path helpers (MG-1025)

**Input**: Design documents from `specs/1025-mg-1025-one-durable-atomic-writer-read/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/file-io-paths.md, quickstart.md

**Tests**: requested (SC-001..SC-005); each story's tests are written before the code they cover; the forwards switch
over only after the new routine's tests pass.

**Start rule**: implement starts only after the lead reports MG-1018 done (and MG-1006 done); MG-1023 implemented on the
branch. Builds/tests only through the token wrappers (`-DMODE=try`, `-j 8`, below-normal, ctest `-j 4 --timeout 900`).

## Phase 1: Setup

- [ ] T001 Merge state: the branch contains the MG-1018 merge the lead names and MG-1023's headers; record the base SHA in the implement commit
- [ ] T002 Create `tests/core/util/file_io_check.cpp` with a case dispatcher (`faults`, `kill`, `kill_child`, `race`, `read`, `paths`) printing `file_io_check: OK`

## Phase 2: Foundational

- [ ] T003 Append to `tests/core/CMakeLists.txt`: `mg_test_program(mg_core_tests util_file_io_check util/file_io_check.cpp)` linking `mg_core` and the existing `mg_test_harness` library (tests/harness/harness.cmake, provides `mgh::run`; if mg_core_tests cannot take it without a CMake change outside the append, build the case as its own small program `mg_util_file_io_check` in the same append); tests `core.util_save_atomic_faults`, `core.util_save_atomic_kill` (passes `$<TARGET_FILE:mg_core_tests>` and a work folder under the build tree), `core.util_save_atomic_race`, `core.util_read_limited`, `core.util_paths`; work folders under `${CMAKE_CURRENT_BINARY_DIR}/util_file_io`; `RUN_SERIAL` on the kill test
- [ ] T004 Append `io.open` and `io.backup` to `include/midigenesis/core/errors.h` (append-only)
- [ ] T005 Declare in `include/midigenesis/core/platform.h`: `enum class SaveStep { None, Create, Write, Flush, Backup, Replace }`, `struct SaveOptions { bool keepBackup = false; SaveStep failAt = SaveStep::None; bool pauseBeforeReplace = false; }`, `mg::Status saveAtomic(const std::filesystem::path&, std::string_view, const SaveOptions& = {})`, `mg::Result<std::string> readLimited(const std::filesystem::path&, std::size_t)`

## Phase 3: User Story 1 - A failed save never damages the previous file (P1)

**Independent test**: `core.util_save_atomic_faults`, `_kill`, `_race`.

- [ ] T006 [US1] Write the `faults` cases: for each SaveStep Create/Write/Flush/Backup/Replace with `failAt`, an existing target with hand-recorded SHA-256 keeps that hash, the code is `io.open`/`io.write`/`io.write`/`io.backup`/`io.rename`, and the folder has no `.<name>.*.tmp`; success case reads back identical bytes; `keepBackup` writes `<target>.bak` with the old bytes and overwrites an existing `.bak`; no `.bak` when the target did not exist; zero-byte content; a non-ASCII file name; target folder missing -> `io.open`; target is a folder -> `io.open` or `io.rename` with nothing left behind
- [ ] T007 [US1] Write the `kill` / `kill_child` cases: the parent runs `<runner> util_file_io_check kill_child <dir>` through `mgh::run` with a 60 s timeout; the child saves with `pauseBeforeReplace` after creating `<dir>/marker`; the parent waits up to 30 s for the marker, the harness kills the child tree; the target keeps its old hash; a second save succeeds and the leftover temp of the child is still not the target
- [ ] T008 [US1] Write the `race` case: 20 rounds, two threads save distinct 64 KiB contents to one target; after each round the target equals one of them and no temp file of either remains
- [ ] T009 [US1] Implement the portable part in `src/platform/platform.cpp`: temp name `.<target filename>.<pid>-<counter>.tmp` in the target's folder, backup copy, cleanup on every failure, fault switch checks, `pauseBeforeReplace` (block forever)
- [ ] T010 [P] [US1] Implement in `src/platform/platform_windows.cpp`: write through a `CreateFileW` handle, `FlushFileBuffers`, `MoveFileExW(MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)`
- [ ] T011 [P] [US1] Implement in `src/platform/platform_posix.cpp`: `open`/`write`/`fsync`, `rename`, folder `open(O_RDONLY)` + `fsync`; folder-flush failure returns `io.rename` "replaced, but the folder could not be flushed: <path>"
- [ ] T012 [US1] Switch `writeTextAtomic` in `src/core/project.cpp` and `midi::writeFileAtomic` in `src/midi/smf.cpp` to forward to `saveAtomic`, mapping each code to their exact current messages (research R4)

## Phase 4: User Story 2 - One reader (P1)

**Independent test**: `core.util_read_limited`.

- [ ] T013 [US2] Write the `read` cases: missing path `io.not_found` naming the path; folder `io.not_found`; over limit `io.too_large` with no content; empty file -> empty success; normal file bytes; `readText` and `midi::readFileBytes` keep their messages on the same inputs (strings recorded from today's code before the switch)
- [ ] T014 [US2] Implement `readLimited` in `src/platform/platform.cpp` (file_size, cap, open, read; never "" for failure)
- [ ] T015 [US2] Switch `readText` (`src/core/project.cpp`) and `midi::readFileBytes` (`src/midi/smf.cpp`) to forward to `readLimited`, keeping codes and messages

## Phase 5: User Story 3 - Containment and path spellings (P2)

**Independent test**: `core.util_paths`.

- [ ] T016 [US3] Write the `paths` cases (at least 10 rows): `C:/a/bc/x` vs `C:/a/b` outside; `C:/a/b/../c` outside; folder itself inside; `C:/A/B/x` inside with Insensitive, outside with Exact; relative target resolved against the current folder; trailing separator; non-ASCII component; a link inside the folder pointing outside (created in the work folder where the platform allows, skipped with a printed note otherwise); `pathToGenericUtf8` gives `/` on every platform
- [ ] T017 [US3] Create `include/midigenesis/core/paths.h` with `CaseRule`, `isInsideDir` (weakly_canonical(absolute) of both, component prefix, empty components skipped), and add `pathToGenericUtf8` to `include/midigenesis/core/fs.h`
- [ ] T018 [US3] Replace `insideDir` in `src/cli/studio_core.cpp:298` and `src/cli/studio_album_export.cpp:86` with `mg::isInsideDir(t, d, mg::CaseRule::Exact)`; run their existing tests (studio core, album export)

## Phase 6: User Story 4 - Repository-root finder (P3)

**Independent test**: `core.util_paths` (root cases).

- [ ] T019 [US4] Add root cases to `paths`: marker two levels up found; no marker -> `io.not_found`
- [ ] T020 [US4] Add `findRepoRoot(start, marker)` to `include/midigenesis/core/paths.h` (absolute + lexically_normal start, walk up, regular-file marker)
- [ ] T021 [US4] Review `findRoot` in `tools/repo_check/helpers/paths.cpp:25`; if identical, make it call `mg::findRepoRoot(start, "CMakePresets.json")` (optional result kept); otherwise leave it and note the difference

## Phase 7: Polish

- [ ] T022 Build Release through the build token
- [ ] T023 Targeted tests through the test token: `^core\.util_`, project/MIDI/golden tests (`project|smf|midi|golden`), studio core and album export tests, repo_check tests touched by T021, `^(governance|docs)\.` (only the four known round8/integ failures allowed); record results
- [ ] T024 Confirm the plan lists every moved caller with old location and every kept copy with its reason (SC-005), and confirm no edits under `tools/evidence/`, `tools/ledger/`, `tests/harness/`, `src/CMakeLists.txt`; and that the kept copies of research R6 are unchanged (`git diff --stat round8/integ`)

## Dependencies & Execution Order

- T001-T005 first. US1 before US2 (both edit project.cpp/smf.cpp; sequential). US3 and US4 share paths.h (US3 then
  US4). US3/US4 are independent of US1/US2.
- Tests before code in every story; forwards (T012, T015) only after their tests pass on the new routine.

## Parallel Opportunities

- T010 and T011 (different platform files).
- US3/US4 work in parallel with US1/US2.

## Implementation Strategy

MVP = US1 (AC02). Then US2, US3, US4. One WIP commit per phase.
