# Implementation Plan: A running studio stays marked as running for as long as it runs

**Branch**: `feat/mg-5306-running-studio-mark` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5306-mg-5306-running-studio-mark/spec.md`

## Summary

The running mark of MG-5277 (in MG-4803, ruling 495) is a run file plus a named lock. The lock is now taken and held by one
thread of the studio that is started with the first mark and lives until the process ends, so it no longer goes with the pool
thread of a send (FR-001). The reading of `running/` passes over names that are not run files' names instead of giving up
(FR-002). An opening first finds the reservations that could be given back, and reads `running/` only when there is at least one
(FR-003). A studio that marks itself removes the run files of ended studios (FR-004). Nothing the person sees changes.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows, GCC/Clang on Linux, Apple Clang on macOS)

**Primary Dependencies**: none new; `platform::NamedProcessLock` (src/platform), the standard library's thread, mutex,
condition_variable and future

**Storage**: files in `<folder>/running/` (`<start ms>-<token>.run`, empty), unchanged in form

**Testing**: the core check `api_verb_route_check` (tests/ai/budget/api_verb_route_check.cpp) with real child processes started by
the check itself; a new case `running_mark`, registered as `backlog.mg_5306.running_mark` in tests/core/CMakeLists.txt and run
by `core.api_verb_route` (case list `all`)

**Target Platform**: Windows x64 (where fault 1 shows), Linux x64 and macOS arm64 (same code, the tests pass before and after)

**Project Type**: desktop studio; the change is in the Qt-free core library (mg_core, src/ai)

**Performance Goals**: an opening with nothing to give back reads `running/` 0 times (SC-003)

**Constraints**: mg_core stays Qt-free; no platform branch in the route; an opening that gives nothing back writes nothing
(MG-4716 SC-001); no words change; in this worktree text and code get a syntax check only, the build and the tests run where the
lead says

**Scale/Scope**: one source file and one test file; a handful of studios per folder

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: no new tool; the same code on the three platforms, no `_WIN32` in the route. Pass.
- II. Local-first, deterministic core: mg_core gains no Qt and no network; the thread is the standard library's. Pass.
- III. Modular engines: the change stays inside src/ai/api_verb_route.cpp; the platform seam is unchanged. Pass.
- IV. MIDI correctness: not touched. Pass.
- V. Proportionate, honest verification: tests first; each new check is red on the code before its fix (fault 1 on Windows only,
  said so); FR-003 is checked by reading, said so; nothing is claimed as run before a log exists. Pass.
- VI. No unsupported claims: the four faults were found by reading, not seen in a run; the spec says so. Pass.
- VII. Privacy: no data leaves the machine; the run files hold no content. Pass.

Re-check after Phase 1: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/5306-mg-5306-running-studio-mark/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/running-mark.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/ai/api_verb_route.cpp                 # the holding thread, the run name reading, giveBackNeverSent's order, the tidy step
tests/ai/budget/api_verb_route_check.cpp  # case running_mark and its child studio_marked_on_thread
tests/core/CMakeLists.txt                 # backlog.mg_5306.running_mark
```

**Structure Decision**: everything stays in the route's file; include/midigenesis/ai/api_verb_route.h is unchanged
(`markStudioRunning` keeps its form).

## Complexity Tracking

None.
