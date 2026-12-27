# Implementation Plan: Tests and the gate clean up their temporary folders

**Branch**: `feat/mg-4425-4426-cleanup` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4426-mg-4426-tests-and-gate-clean-temp-folders/spec.md`

## Summary

All C++ test programs start in one `main()` (tests/support/mg_test_runner_main.cpp). Before the program runs, it makes
one run folder inside the temporary folder, points `TEMP`, `TMP` and `TMPDIR` at it and holds an owner note in it. It
removes the folder when the process ends, and at the next start removes left-overs of the same program whose note nobody
holds. The gate does the same with one folder for its test steps. Four Python tests get their one-line fix.

## Technical Context

**Language/Version**: C++20 (tests/support), CMake script mode 3.25, Python for the four existing tests only

**Primary Dependencies**: none new; `mgtest::removeTree` and `cleanupTemp` of tests/support/mg_temp_dir.h

**Storage**: run folder `<temp>/mgt-<program hash>-<process>` with the note `mg-run`; gate `<temp>/mgg-<time>` with `gate-run`

**Testing**: CTest `core.test_temp_root` (script over a real runner with a planted probe program),
`governance.r6_gate_temp` (planted gates in a made-up repository), `governance.temp_leak_extended` (the four Python tests become its subjects)

**Target Platform**: Windows x64, Linux, macOS

**Project Type**: test support and repository tooling

**Performance Goals**: one folder listing with a name filter and one small file for each start: a few milliseconds

**Constraints**: short names, because long paths break tests on Windows (15 characters for each run folder); no product
code changes

**Scale/Scope**: about 1,500 registered runs of the three runners in the suite

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Two small platform parts (hold a file, process number) in one test header. Pass |
| II Offline core | `mg_core` is not touched; the header has no Qt. Pass |
| V Honest verification | Each keeping rule has a planted folder; no test result changes when a removal fails. Pass |
| VII Privacy | The note holds the program name and process number only. Pass |
| Tooling is C++ and CMake | No new Python; four existing lines change. Pass |

After the design: unchanged, no violation.

## Design

**Hold.** The note is opened so that others may read but not write or delete it, and stays open until the end. Windows:
`CreateFileW` with share mode read only. Linux and macOS: `flock`, shared. A test program started by another run opens
the note of that run for reading in the same way, so the note stays held until the last of them ends. A run that sweeps
asks for the note exclusively; if it gets it, nobody else has it.

**Start.** 1. A run folder of a parent is named in `MG_TEST_TEMP_ROOT` and is there: hold its note, done. 2. Sweep: each
folder `mgt-<own hash>-*` whose note names this runner and program and can be held exclusively is removed. 3. Make
`mgt-<own hash>-<process>` (new; when it exists, `-2`, `-3`, ...), write and hold the note, set the variables.

**End.** A static object made in `main()` before the program starts: its destructor runs after `return` and after
`std::exit`. It leaves the folder as current folder if needed, closes the note and calls `cleanupTemp`. `_Exit`, crashes
and kills skip it; the next start does the work.

**Qt settings.** `QtTestIsolation` makes `<temp>/mg-qtest-<random>`, now inside the run folder, and
`<user data>/qttest/mg-qtest-<random>`. The sweep collects these names from a left-over before removing it, and
`QtTestIsolation` removes the user data folders with exactly these names.

**Gate.** After `_gate_prepare`, the gate makes `mgg-<time>` in its temporary folder and holds `gate-run` with
`file(LOCK ... GUARD PROCESS)`; each workflow step holds it again and touches it. Only the test steps get it, innermost in
their command (`cmake -E env TEMP=...`): the job runner and the build steps start the compiler cache server, which lives on
and keeps the temporary folder it was started with, and `cmake/msvc_env.cmake` sets the variables further out. Earlier
`mgg-*` folders go when the lock is free and the note is an hour old. After the manifest of a pass is written, the folder goes.
The removal of old `mg*` entries skips the gate folders, entries with a `.git`, and names with a protected name.

## Project Structure

### Documentation (this feature)

```text
specs/4426-mg-4426-tests-and-gate-clean-temp-folders/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, converge.md
├── contracts/run-folders.md
└── checklists/requirements.md, removal-safety.md
```

### Source Code (repository root)

```text
tests/support/mg_temp_root.h                   # new: run folder, hold, sweep
tests/support/mg_test_runner_main.cpp          # makes it before the program starts
tests/support/mg_test_main.h                   # QtTestIsolation removes the user data of swept runs
tests/core_standalone/temp_root_probe.cpp, tests/qt/temp_root_qt_probe.cpp   # new: planted programs
tests/governance/temp_root_test.cmake          # new: core.test_temp_root
cmake/gate.cmake                               # gate run folder
tests/r6/gate_workflow/temp_test.cmake         # new: governance.r6_gate_temp
tests/r6/e04|e50|e56|e58/test_*_entry.py       # old side removed
docs/guides/build.md                           # Tests under load
```

**Structure Decision**: one header for the runner; the rest extends what exists.

## Complexity Tracking

No violations.
