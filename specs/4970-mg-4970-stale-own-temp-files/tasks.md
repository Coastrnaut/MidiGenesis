# Tasks: a stopped save's own temporary file is cleared at the next save (MG-4970)

**Input**: spec.md (clarifications 2026-12-25 and 2026-12-26), plan.md, research.md R1-R5, quickstart.md.
**Tests**: required (spec FR-005); each plant goes red with its own case, then green. Tick a task only from the log or
diff it names.

## Phase 1: Foundational (blocks the story)

- [ ] T001 Declare `std::string computerMark()` in include/midigenesis/core/platform.h and `computerMark(name, installation)` ("16 lowercase hex characters derived from the computer's name and the id of its installation, the same on every run of this computer and different on two computers of the same name"; "" when one of the two cannot be read); implement it in src/platform/platform.cpp (FNV-1a 64 of the lowercased UTF-8 name, computed once) over a per-platform `detail::computerName()` and `detail::installationId()` (MachineGuid; /etc/machine-id; gethostuuid) in src/platform/platform_windows.cpp (GetComputerNameExW ComputerNamePhysicalDnsFullyQualified) and src/platform/platform_posix.cpp (gethostname)
- [ ] T002 Declare and implement `bool processKnownGone(long long pid)` in include/midigenesis/core/platform.h, src/platform/platform_windows.cpp, src/platform/platform_posix.cpp (code in 1c5a7ea73a; open until a build log proves it)

## Phase 2: User Story 1 - no hidden leftovers after a stopped save (P1)

**Independent test**: plant `.<name>.<this mark>.<id of an ended process>-1.tmp` beside a target, save it: the planted file is gone and the target holds the new bytes; another computer's or an unmarked leftover stays.

- [ ] T003 [US1] Tests in tests/core/util/file_io_check.cpp (under the test's own temporary root): the kill case expects the killed child's leftover gone after the next save (FR-005 a); `core.util_save_clears_stopped_saves` (tests/core/CMakeLists.txt) keeps this process's own id (b) and the id of a child that still runs until it has ended (b2), two computers of the same name have two marks, the look-alikes and a folder of the pattern's name (c), a leftover with another computer's mark and an ended id, and an unmarked leftover with an ended id (c2), and a held leftover with the save succeeding (d) (first part in 1c5a7ea73a and be75ad5370; the c2 cases and the marked names are open)
- [ ] T004 [US1] In src/platform/platform.cpp `saveAtomic`: name the temporary file `.<target name>.<mark>.<pid>-<n>.tmp` (old form when the mark is ""); before writing, list the folder once and remove plain files named exactly `.<target name>.<this mark>.<digits>-<digits>.tmp` whose id is not `currentProcessId()` and is `processKnownGone`; nothing when the mark is ""; ignore every error (the unmarked form is in 1c5a7ea73a; the mark is open)
- [ ] T005 [US1] Update the saver's comment in include/midigenesis/core/platform.h (the marked name, what is cleared, what is kept)
- [x] T006 [P] [US1] Check every reader of the temporary name for the new form: tests/core/util/file_io_check.cpp `leftovers`, tests/cli/group5_midi_export_e2e.cmake (glob `.<clip>.*.<pid>-*.tmp`), and any other match of `-1.tmp` or `.tmp"` under src/ and tests/ named in the commit (diff f9352cf855: src/workspace/archive.cpp path budget 24 -> 41, tests/reliability/rel_support.h and file_io_check.cpp prefix match covers both forms; the group5 glob matches the marked form)

## Phase 3: Checks (after gate 7's quiet test step, about 01:40 EST 12-26)

- [x] T007 Plants in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4970/: no clearing (red: FR-005 a), liveness not checked (red: b), looser name match (red: c), mark not compared (red: c2); `git apply --check` log (q1-q4, C:/GIT/MidiGenesis-tmp/spec-handover/mg-4970/apply-check.log at f9352cf855)
- [ ] T008 Build mg_core_tests through the build token (one token per plant build); run `^core\.util_(save_.*|replace_file|place_new_file|read_limited|paths|midi_export_digest)$` green; each plant red with its own case, then green; one save beside 10,000 entries timed; logs in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4970/
- [ ] T009 `cli.group5_midi_export_e2e` 20 times at -j 8 through the test token (FR-005 d); log in the same folder
- [ ] T010 Converge through the Skill tool

## Dependencies

T001, T002 → T003 → T004 → T005; T006 after T004; T007 after T005; T008 after T007 and the quiet step; T009 after T008; T010 last.

## Phase 4: Convergence

- [ ] T011 Run the six planted faults on the present code, only after the owner's yes: patches n1 (no clearing), n2 (liveness not checked), n3 (looser name match), n4 (mark not compared), n5 (the age not looked at) and n6 (no second name) in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4970/, each red with its own case in tests/core/util/file_io_check.cpp, then green; they replace q1-q4, which no longer apply, per FR-005 (partial)
- [ ] T012 Run `core.util_save_clears_stopped_saves`, `core.util_save_long_name`, `core.util_save_atomic_kill` and `cli.group5_midi_export_e2e` on Linux and macOS (the link of the pattern's name, the 7 days, a name of 232 bytes), per FR-005 (c), (e), (f) and SC-004 (partial)
