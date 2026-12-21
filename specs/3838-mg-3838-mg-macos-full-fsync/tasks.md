# Tasks: macOS durable flush asks the drive to empty its cache (MG-3838)

**Input**: spec.md, plan.md, contracts/platform-flush.md

## Phase 1: Setup

- [X] T001 Declare `DurableFlushCounts`, `durableFlushCounts()` and `setPlainFlushOnlyForTest(bool)` in include/midigenesis/core/platform.h

## Phase 2: Foundational

- [X] T002 Windows: `durableFlushCounts()` returns all 0 and `setPlainFlushOnlyForTest` does nothing, in src/platform/platform_windows.cpp; no other Windows change (placed in the shared src/platform/platform.cpp: the counters and the plant switch are declared there for every platform; Windows never counts, so its outputs are unchanged)

## Phase 3: User Story 1 - full flush on macOS (P1)

- [X] T003 [US1] `durableSync(int fd)` in src/platform/platform_posix.cpp: macOS and not planted -> count fullAsked, `fcntl(fd, F_FULLFSYNC)`; on failure count fullRefused; then count plain and `fsync(fd)`; plus the counters and the plant switch
- [X] T004 [US1] Use `durableSync` for the temporary file in `writeNewFileDurably`, in `flushFileDurably` and in the EINTR loop of `flushNaming` (src/platform/platform_posix.cpp)
- [X] T005 [US1] Test mode `full_flush` in tests/core/util/file_io_check.cpp: a save over an existing file; macOS: at least 2 full flushes asked; the same check rejects a save made with the plant switch on; Linux: 0 full flushes and at least 2 plain; Windows: prints skipped; register `core.util_save_full_flush` in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - Linux and Windows unchanged (P1)

- [X] T006 [US2] Run the existing `core.util_save_atomic_faults`, `core.util_save_atomic_kill`, `core.util_replace_file`, `core.util_place_new_file` unchanged on Windows; compile-check the POSIX file as far as possible on this machine

## Phase 5: User Story 3 - cut-off write (P2)

- [X] T007 [US3] Test mode `cut_off` in tests/core/util/file_io_check.cpp: lower RLIMIT_FSIZE below the new size, ignore SIGXFSZ, save a large file over the old one, expect failure, the old file byte-identical and no temporary file, then restore the limit; Windows: prints skipped; register `core.util_save_cut_off`

## Phase 6: Polish

- [X] T008 Gate core-step list and honesty entries for the two tests if needed; record the results and the pending macOS run in the spec folder

## Dependencies

T001 -> T002, T003 -> T004 -> T005; T007 after T001. T006 after T004.
