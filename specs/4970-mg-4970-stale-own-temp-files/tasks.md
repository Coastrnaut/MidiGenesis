# Tasks: a stopped save's own temporary file is cleared at the next save (MG-4970)

**Input**: spec.md (clarifications 2026-12-25, 2026-12-26 and 2026-12-28), plan.md, research.md R1-R7, quickstart.md.
**Tests**: required (spec FR-005); each plant goes red with its own case, then green. Tick a task only from the log or
diff it names. The ticks of 2026-12-28 follow the outside reading C:/GIT/MidiGenesis-tmp/closeout/converge-4970-g13.md at 008453580e.

## Phase 1: Foundational (blocks the story)

- [x] T001 Declare `std::string computerMark()` in include/midigenesis/core/platform.h and `computerMark(name, installation)` ("16 lowercase hex characters derived from the computer's name and the id of its installation, the same on every run of this computer and different on two computers of the same name"; "" when one of the two cannot be read); implement it in src/platform/platform.cpp (FNV-1a 64 of the lowercased UTF-8 name, computed once) over a per-platform `detail::computerName()` and `detail::installationId()` (MachineGuid; /etc/machine-id; gethostuuid) in src/platform/platform_windows.cpp (GetComputerNameExW ComputerNamePhysicalDnsFullyQualified) and src/platform/platform_posix.cpp (gethostname)
- [x] T002 Declare and implement `bool processKnownGone(long long pid)` in include/midigenesis/core/platform.h, src/platform/platform_windows.cpp, src/platform/platform_posix.cpp (code in 1c5a7ea73a; built and green in mg4970-486-green.log)

## Phase 2: User Story 1 - no hidden leftovers after a stopped save (P1)

**Independent test**: plant `.<name>.<this mark>.<id of an ended process>-1.tmp` beside a target, save it: the planted file is gone and the target holds the new bytes; another computer's or an unmarked leftover stays.

- [x] T003 [US1] Tests in tests/core/util/file_io_check.cpp (under the test's own temporary root): the kill case expects the killed child's leftover kept while it is young and gone after a save once it is 8 days old (FR-005 a, e); `core.util_save_clears_stopped_saves` (tests/core/CMakeLists.txt) keeps this process's own id (b) and the id of a child that still runs until it has ended (b2), two computers of the same name have two marks, the look-alikes, a folder and a link of the pattern's name (c; the link only where links can be made), a leftover with another computer's mark and an ended id, and an unmarked leftover with an ended id (c2), files younger than 7 days and one dated tomorrow (e), and a held leftover with the save succeeding (Story 1 scenario 5); `core.util_save_long_name`: a save whose path or name only fits without the mark (f)
- [ ] T004 [US1] In src/platform/platform.cpp `saveAtomic`: name the temporary file `.<target name>.<mark>.<pid>-<n>.tmp` (old form when the mark is ""); before writing, list the folder once and remove plain files named exactly `.<target name>.<this mark>.<digits>-<digits>.tmp` whose id is not `currentProcessId()` and is `processKnownGone` and which were last written 7 days ago or earlier; nothing when the mark is ""; when the marked name can't be created, try the name without the mark once (FR-006); ignore every error. Open until T013 is proven: a damaged name beside the target made the save throw
- [x] T005 [US1] Update the saver's comment in include/midigenesis/core/platform.h (the marked name, what is cleared, what is kept)
- [x] T006 [P] [US1] Check every reader of the temporary name for the new form: tests/core/util/file_io_check.cpp `leftovers`, tests/cli/group5_midi_export_e2e.cmake (glob `.<clip>.*.<pid>-*.tmp`), and any other match of `-1.tmp` or `.tmp"` under src/ and tests/ named in the commit (diff f9352cf855: src/workspace/archive.cpp path budget 24 -> 41, taken back in f9fa5642ed because of FR-006, tests/reliability/rel_support.h and file_io_check.cpp prefix match covers both forms; the group5 glob matches the marked form)

## Phase 3: Checks (after gate 7's quiet test step, about 01:40 EST 12-26)

- [x] T007 Plants in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4970/: no clearing (red: FR-005 a), liveness not checked (red: b), looser name match (red: c), mark not compared (red: c2); `git apply --check` log (q1-q4, C:/GIT/MidiGenesis-tmp/spec-handover/mg-4970/apply-check.log at f9352cf855; they no longer apply, n1-n6 of T011 replace them)
- [x] T008 Build mg_core_tests through the build token; run `^core\.util_(save_.*|replace_file|place_new_file|read_limited|paths|midi_export_digest)$` green; one save beside 10,000 entries timed; logs mg4970-486-green.log and mg4970-timing.log in C:/GIT/MidiGenesis-tmp/closeout/logs-a12b-g12/ (the red plants are T011's)
- [x] T009 `cli.group5_midi_export_e2e` 20 times at -j 8 through the test token (FR-005 d); log mg4970-group5-20.log in C:/GIT/MidiGenesis-tmp/closeout/logs-a12b-g12/
- [x] T010 Converge through the Skill tool

## Dependencies

T001, T002 → T003 → T004 → T005; T006 after T004; T007 after T005; T008 after T007 and the quiet step; T009 after T008; T010 last. T013 and T014 before T011 and T012.

## Phase 4: Convergence

- [ ] T011 Run the six planted faults on the present code, only after the owner's yes: patches n1 (no clearing), n2 (liveness not checked), n3 (looser name match), n4 (mark not compared), n5 (the age not looked at) and n6 (no second name) in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4970/, each red with its own case in tests/core/util/file_io_check.cpp, then green, one build token per plant build; they replace q1-q4, which no longer apply, per FR-005 (partial)
- [ ] T012 Run `core.util_save_clears_stopped_saves`, `core.util_save_long_name`, `core.util_save_beside_damaged_name`, `core.util_save_to_damaged_name`, `core.util_save_atomic_kill` and `cli.group5_midi_export_e2e` on Linux and macOS (the link of the pattern's name, the 7 days, a name of 232 bytes), per FR-005 (c), (e), (f) and SC-004 (partial)
- [x] T013 [US1] A file with a damaged name beside the target (outside reading, finding 1): `core.util_save_beside_damaged_name` in tests/core/util/file_io_check.cpp, red on the program before the repair and green with it; in src/platform/platform.cpp `clearStoppedSaves` compares names in the system's own form and lets no error out, per FR-004 and FR-005 (d2). Logs of 2026-12-28 in C:/GIT/MidiGenesis-tmp/closeout/mg-4970/, both with the tests of f647d3cd51: slot4-red.log (src/platform/platform.cpp whole from 6240ab9578: the save throws), slot4-green.log (f647d3cd51 as it is). An earlier red run proved nothing: the test's own helper threw first; f647d3cd51 mends it
- [x] T014 [US1] A damaged name of the target itself or of the held file (ruling 492): `core.util_save_to_damaged_name` in tests/core/util/file_io_check.cpp, red on the program before the repair and green with it; in src/platform/platform.cpp `nativeUtf8` shows the damaged part as U+FFFD instead of throwing, and `renameFolder` uses it, per FR-007. Logs of 2026-12-28 in C:/GIT/MidiGenesis-tmp/closeout/mg-4970/, both with the tests of f647d3cd51: slot4-red.log (src/platform/platform.cpp whole from 6240ab9578), slot4-green.log (f647d3cd51 as it is)
