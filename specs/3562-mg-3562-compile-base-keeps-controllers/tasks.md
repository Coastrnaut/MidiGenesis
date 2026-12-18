# Tasks: Compiling over a song names every controller it leaves out

**Input**: Design documents from `specs/3562-mg-3562-compile-base-keeps-controllers/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/compile-base-controllers.md, quickstart.md
**Tests**: requested by the acceptance ("with one planted case").

## Phase 1: Setup

- [X] T001 Register the check program `compile_base_controllers_check` and the tests `cli.compile_base_controllers_function` and `cli.compile_base_controllers_commands` (PASS_REGULAR_EXPRESSION `compile_base_controllers_check: OK`) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add the comparison in src/mgl/compiler.cpp after the score is validated: for each track of the compiled song whose base track of the same name exists and is not locked, count base events with no equal event (same tick, kind, number, value; with multiplicity) in the compiled track, grouped per controller

## Phase 3: User Story 1 - The person learns which controllers a compile leaves out (P1)

**Goal**: one warning per track naming each controller with count and bars.
**Independent test**: `cli.compile_base_controllers_function`.

- [X] T003 [US1] Write the warning `mgl.compile.base_controllers_dropped` in src/mgl/compiler.cpp with the message, order ("program change, controller numbers ascending, pitch bend, channel pressure, pressure on keys ascending"), bars from 1 and hint of contracts/compile-base-controllers.md; path `/tracks/<plan index>`, location of the plan's track
- [X] T004 [US1] Planted case in tests/core_standalone/compile_base_controllers_check.cpp mode `function`: Keys with controller 7 (bar 1) and 64 (bars 2-3), Bass with a program change and a bend; exact names, counts and bars; no name for an event a PATCH writes again; none for a locked track; none for a song without controllers; none without a base; the compiled song equal to the compile over the song without controllers

## Phase 4: User Story 2 - Every door says the same (P2)

**Goal**: the command line prints the warning and writes the same bytes.
**Independent test**: `cli.compile_base_controllers_commands`.

- [X] T005 [US2] Mode `commands EXE WORK_DIR` in tests/core_standalone/compile_base_controllers_check.cpp: `mgl compile PLAN --base SONG --out a.mid` and over the song without controllers; both exit 0, equal MIDI bytes, the warning only in the first output

## Phase 5: Polish

- [X] T006 Build Release through the build token, run `ctest -R "^cli\.(compile_base_controllers|locks_before_saving|mgl_)"` and the mgl suite, then `ctest --preset agent-ninja-product` (tests/ and CMake changed)
- [X] T007 Confirm no chart test changes result: run the `chart` targeted tests

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007. US2 depends on US1 (same warning).

## Parallel opportunities

T004 and T005 are in one file; none run in parallel.

## Implementation strategy

MVP is US1 (T001-T004); US2 adds the command-line case.

## Converge (2026-12-18)

Assessed the code against spec, plan, contracts and tasks after the final build: every functional requirement is built and
covered by its planted cases; no unbuilt work remains, so no task is appended. Product guards on the branch: 2374/2377
before the last fixes; the journey goldens and the diagnostic registry and quality reports were then regenerated and those
tests pass. The one remaining failure, `core.r7_linux_build_part1` (std::errc needs <system_error> in
src/export/production_midi.cpp:1277), is present at the branch base 73240b667 and is outside this group.
