# Tasks: a stopped save's own temporary file is cleared at the next save (MG-4970)

**Tests**: required (spec FR-005).

## Phase 1: User Story 1 - no hidden leftovers after a stopped save (P1)

- [ ] T001 [US1] Tests in tests/core/util/file_io_check.cpp under the test's own temporary root: (a) a leftover named with the id of a child process that has ended is removed by the next save; (b) one named with the test's own id is kept; (c) look-alikes (`clip.mid.1-1.tmp`, `.clip.mid.abc-1.tmp`, `.other.mid.<id>-1.tmp`, a folder of the pattern's name) are kept; (d) a read-only leftover stays and the save succeeds
- [ ] T002 [US1] Declare `bool processKnownGone(long long pid)` in include/midigenesis/core/platform.h; implement it in src/platform/platform_windows.cpp (OpenProcess fails with ERROR_INVALID_PARAMETER, or exit code not STILL_ACTIVE) and src/platform/platform_posix.cpp (kill(pid, 0) fails with ESRCH); pid <= 0 or out of range is not gone
- [ ] T003 [US1] In src/platform/platform.cpp `saveAtomic`, before the temporary file is written: list the target's folder once, remove plain files of the exact pattern whose id is not `currentProcessId()` and `processKnownGone`; ignore every error
- [ ] T004 [US1] Update the saver's comment in include/midigenesis/core/platform.h (what is cleared and when)

## Phase 2: Checks (after gate 6)

- [ ] T005 Build mg_core_tests and run `core.util_file_io*` green; plants (no clearing; liveness not checked; looser name match) each red with its own case, then green; measure one save beside 10,000 entries; logs in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4970/
- [ ] T006 `cli.group5_midi_export_e2e` 20 times at -j 8 (FR-005 d)
- [ ] T007 Converge through the Skill tool

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007.
