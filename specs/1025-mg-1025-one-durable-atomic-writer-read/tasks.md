# Tasks: One durable atomic writer, one reader and shared path helpers (MG-1025)

**Input**: Design documents from `specs/1025-mg-1025-one-durable-atomic-writer-read/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/file-io-paths.md, quickstart.md

**Tests**: requested (SC-001..SC-005); each story's tests are written before the code they cover; the forwards switch
over only after the new routine's tests pass.

**Start rule**: implement starts only after the lead reports MG-1018 done (and MG-1006 done); MG-1023 implemented on the
branch. Builds/tests only through the token wrappers (`-DMODE=try`, `-j 8`, below-normal, ctest `-j 4 --timeout 900`).

## Phase 1: Setup

- [X] T001 Merge state: the branch contains the MG-1018 merge the lead names and MG-1023's headers; record the base SHA in the implement commit
- [X] T002 Create `tests/core/util/file_io_check.cpp` with a case dispatcher (`faults`, `kill`, `kill_child`, `race`, `read`, `paths`) printing `file_io_check: OK`

## Phase 2: Foundational

- [X] T003 Append to `tests/core/CMakeLists.txt`: `mg_test_program(mg_core_tests util_file_io_check util/file_io_check.cpp)` linking `mg_core` and the existing `mg_test_harness` library (tests/harness/harness.cmake, provides `mgh::run`; if mg_core_tests cannot take it without a CMake change outside the append, build the case as its own small program `mg_util_file_io_check` in the same append); tests `core.util_save_atomic_faults`, `core.util_save_atomic_kill` (passes `$<TARGET_FILE:mg_core_tests>` and a work folder under the build tree), `core.util_save_atomic_race`, `core.util_read_limited`, `core.util_paths`; work folders under `${CMAKE_CURRENT_BINARY_DIR}/util_file_io`; `RUN_SERIAL` on the kill test
- [X] T004 Append `io.open` and `io.backup` to `include/midigenesis/core/errors.h` (append-only)
- [X] T005 Declare in `include/midigenesis/core/platform.h`: `enum class SaveStep { None, Create, Write, Flush, Backup, Replace }`, `struct SaveOptions { bool keepBackup = false; SaveStep failAt = SaveStep::None; bool pauseBeforeReplace = false; }`, `mg::Status saveAtomic(const std::filesystem::path&, std::string_view, const SaveOptions& = {})`, `mg::Result<std::string> readLimited(const std::filesystem::path&, std::size_t)`

## Phase 3: User Story 1 - A failed save never damages the previous file (P1)

**Independent test**: `core.util_save_atomic_faults`, `_kill`, `_race`.

- [X] T006 [US1] Write the `faults` cases: for each SaveStep Create/Write/Flush/Backup/Replace with `failAt`, an existing target with hand-recorded SHA-256 keeps that hash, the code is `io.open`/`io.write`/`io.write`/`io.backup`/`io.rename`, and the folder has no `.<name>.*.tmp`; success case reads back identical bytes; `keepBackup` writes `<target>.bak` with the old bytes and overwrites an existing `.bak`; no `.bak` when the target did not exist; zero-byte content; a non-ASCII file name; target folder missing -> `io.open`; target is a folder -> `io.open` or `io.rename` with nothing left behind
- [X] T007 [US1] Write the `kill` / `kill_child` cases: the parent runs `<runner> util_file_io_check kill_child <dir>` through `mgh::run` with a 60 s timeout; the child saves with `pauseBeforeReplace` after creating `<dir>/marker`; the parent waits up to 30 s for the marker, the harness kills the child tree; the target keeps its old hash; a second save succeeds and the leftover temp of the child is still not the target
- [X] T008 [US1] Write the `race` case: 20 rounds, two threads save distinct 64 KiB contents to one target; after each round the target equals one of them and no temp file of either remains
- [X] T009 [US1] Implement the portable part in `src/platform/platform.cpp`: temp name `.<target filename>.<pid>-<counter>.tmp` in the target's folder, backup copy, cleanup on every failure, fault switch checks, `pauseBeforeReplace` (block forever)
- [X] T010 [P] [US1] Implement in `src/platform/platform_windows.cpp`: write through a `CreateFileW` handle, `FlushFileBuffers`, `MoveFileExW(MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)`
- [X] T011 [P] [US1] Implement in `src/platform/platform_posix.cpp`: `open`/`write`/`fsync`, `rename`, folder `open(O_RDONLY)` + `fsync`; folder-flush failure returns `io.rename` "replaced, but the folder could not be flushed: <path>"
- [X] T012 [US1] Switch `writeTextAtomic` in `src/core/project.cpp` and `midi::writeFileAtomic` in `src/midi/smf.cpp` to forward to `saveAtomic`, mapping each code to their exact current messages (research R4)

## Phase 4: User Story 2 - One reader (P1)

**Independent test**: `core.util_read_limited`.

- [X] T013 [US2] Write the `read` cases: missing path `io.not_found` naming the path; folder `io.not_found`; over limit `io.too_large` with no content; empty file -> empty success; normal file bytes; `readText` and `midi::readFileBytes` keep their messages on the same inputs (strings recorded from today's code before the switch)
- [X] T014 [US2] Implement `readLimited` in `src/platform/platform.cpp` (file_size, cap, open, read; never "" for failure)
- [X] T015 [US2] Switch `readText` (`src/core/project.cpp`) and `midi::readFileBytes` (`src/midi/smf.cpp`) to forward to `readLimited`, keeping codes and messages

## Phase 5: User Story 3 - Containment and path spellings (P2)

**Independent test**: `core.util_paths`.

- [X] T016 [US3] Write the `paths` cases (at least 10 rows): `C:/a/bc/x` vs `C:/a/b` outside; `C:/a/b/../c` outside; folder itself inside; `C:/A/B/x` inside with Insensitive, outside with Exact; relative target resolved against the current folder; trailing separator; non-ASCII component; a link inside the folder pointing outside (created in the work folder where the platform allows, skipped with a printed note otherwise); `pathToGenericUtf8` gives `/` on every platform
- [X] T017 [US3] Create `include/midigenesis/core/paths.h` with `CaseRule`, `isInsideDir` (weakly_canonical(absolute) of both, component prefix, empty components skipped), and add `pathToGenericUtf8` to `include/midigenesis/core/fs.h`
- [X] T018 [US3] Replace `insideDir` in `src/cli/studio_core.cpp:298` and `src/cli/studio_album_export.cpp:86` with `mg::isInsideDir(t, d, mg::CaseRule::Exact)`; run their existing tests (studio core, album export)

## Phase 6: User Story 4 - Repository-root finder (P3)

**Independent test**: `core.util_paths` (root cases).

- [X] T019 [US4] Add root cases to `paths`: marker two levels up found; no marker -> `io.not_found`
- [X] T020 [US4] Add `findRepoRoot(start, marker)` to `include/midigenesis/core/paths.h` (absolute + lexically_normal start, walk up, regular-file marker)
- [X] T021 [US4] Review `findRoot` in `tools/repo_check/helpers/paths.cpp:25`; if identical, make it call `mg::findRepoRoot(start, "CMakePresets.json")` (optional result kept); otherwise leave it and note the difference

## Phase 7: Polish

- [X] T022 Build Release through the build token
- [X] T023 Targeted tests through the test token: `^core\.util_`, project/MIDI/golden tests (`project|smf|midi|golden`), studio core and album export tests, repo_check tests touched by T021, `^(governance|docs)\.` (only the four known round8/integ failures allowed); record results
- [X] T024 Confirm the plan lists every moved caller with old location and every kept copy with its reason (SC-005), and confirm no edits under `tools/evidence/`, `tools/ledger/`, `tests/harness/`, `src/CMakeLists.txt`; and that the kept copies of research R6 are unchanged (`git diff --stat round8/integ`)

## Dependencies & Execution Order

- T001-T005 first. US1 before US2 (both edit project.cpp/smf.cpp; sequential). US3 and US4 share paths.h (US3 then
  US4). US3/US4 are independent of US1/US2.
- Tests before code in every story; forwards (T012, T015) only after their tests pass on the new routine.

## Parallel Opportunities

- T010 and T011 (different platform files).
- US3/US4 work in parallel with US1/US2.

## Implementation Strategy

MVP = US1 (AC02). Then US2, US3, US4. One WIP commit per phase.

## Notes

- Implement started 2026-12-09 after the lead reported MG-1018 done; G5's 50f6f2050 merged in one go (e688885ba, clean
  merge, no conflicts in append-only, honesty-reason or pins-manifest files), slot re-configured through the build
  token. speckit-implement was invoked through the Skill tool before any MG-1025 code was written.
- T001 base: e688885ba. The first WIP commit e7f35c0af held the tests and the platform implementation (T009-T011)
  together; the forwards (T012, T015) and caller moves came in 7392600a6 only after the five new tests passed on the
  old forwards (t5, 5/5).
- T003: the kill case uses the runner's own argv[0] (absolute) as the child program instead of a
  `$<TARGET_FILE:mg_core_tests>` argument; same binary. mg_core_tests links mg_test_harness for the child session
  (mgh::Session, killed by wait() on timeout).
- T006 kept: the backup step fails before any `.bak` is written. readLimited adds a folder check (a folder is
  io.not_found on every platform); readText maps io.open to its old "short read" io.read.
- T016: the link row ran (directory links available on this machine).
- T021: findRoot and findRepoRoot are identical (absolute, lexically_normal, walk up to a regular-file marker);
  findRoot now forwards and keeps its optional result.
- T022/T023 (2026-12-09, Release build of 54345d5d9 through the tokens, `ctest -j 4 --timeout 900`, regex
  `^core\.util_|project|smf|midi|golden|album|studio_core|platform|repo_check|^(governance|docs)\.`): 479 of 480
  passed, including all five new tests, governance.r6_pin_manifest (entry added in 54345d5d9) and the four tests known
  failing on round8/integ (they pass after the MG-1018 merge). The one failure is governance.r6_evidence_build_record
  (build inputs changed after the MG-769 freeze; expected on every Round 8 branch with build input).
- T024: `git diff --stat e688885ba` shows no change under tools/evidence, tools/ledger, tests/harness or
  src/CMakeLists.txt and none in the kept copies of research R6; platform.cpp readBytes/writeBytes unchanged.

## Phase 8: Convergence

- [X] T025 Keep the forwards' old results for a folder path per FR-011/FR-006 (contradicts): MSVC `file_size` on a folder succeeds with 0 (checked 2026-12-09 with a one-off cl build), so before MG-1025 `readText` returned an empty success and `midi::readFileBytes` returned `io.open` "cannot open '<p>'" for a folder on Windows, while both now return `io.not_found` through `readLimited`'s folder check; make each forward give its old result for a folder (readLimited itself keeps io.not_found) and add a `read` case row for each
- T025 result: forwards give their old folder results (Windows: readText empty success, readFileBytes io.open "cannot open '<p>'"); new read rows; 78/78 of `^core\.util_|project|smf|midi|golden` passed on the rebuilt tree (2026-12-09).

## Phase 9: Convergence

- [ ] T026 Add a `midi_digest` case to `tests/core/util/file_io_check.cpp` and register `core.util_midi_export_digest` in `tests/core/CMakeLists.txt` (PASS_REGULAR_EXPRESSION "file_io_check: OK"): a small fixed song as a hand-typed SMF byte list equals `writeSmf` of the same SmfFile; saved through `midi::writeFileAtomic` and through a frozen copy of the legacy plain binary-stream write, both files have the hand-recorded SHA-256; read back through `midi::readFileBytes` + `readSmf` every event keeps its order and re-serializes to the same digest; `readFileBytes` with a cap one byte under the size gives `io.too_large` and no content, `readSmf` with `maxEventsTotal` under the count gives `midi.too_many_events`; the export path is inside its folder and a `..` path is not (`mg::isInsideDir`) per FR-013, SC-006 (missing)
