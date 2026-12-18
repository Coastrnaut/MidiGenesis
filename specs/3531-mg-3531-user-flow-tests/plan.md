# Implementation Plan: Tests for the user flows that are partly tested or not tested (first slice)

**Branch**: `feat/mg-3531-flow-tests` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Tests and two guide sections only. A 19-row flow table with its own check (`docs.user_flows`); a fixed-seed fuzz of the
in-app propose tool (`core.propose_change_fuzz`, plus its planted run); one piano-roll test for W7-36; one start test of
the real studio program on an existing song workspace for W7-60 (`studio.startup_workspace`, plus its planted run); two
troubleshooting sections that close MG-3532's rows S-18 and C-06. No file under src/ or include/ changes.

## Technical Context

**Language/Version**: C++20 (tests), CMake 3.25 script mode (table check, studio start test), Markdown (guide)
**Primary Dependencies**: mg_core and mg_mcp (fuzz, as core.role_tool_use links them); Qt 6 Test (piano-roll test in
mg_studio_tests); the built programs midigenesis_studio and midigenesis_ws (start test)
**Storage**: temporary song workspaces in the build tree only
**Testing**: CTest; each new test is judged by its exit code or by the runner's "name: OK" line, and each has a planted run
**Target Platform**: Windows x64 (record); the Qt tests also register on Linux and macOS like their neighbours
**Project Type**: desktop application plus command lines (tests only here)
**Performance Goals**: fuzz under 30 s, start test under 60 s, table check under 30 s
**Constraints**: no product source change; no provider call; dev and synthetic fixtures; Qt-free core test stays Qt-free
**Scale/Scope**: 19 table rows, 512 fuzz cases, 3 flow tests, 2 guide sections

## Constitution Check

| Principle | How this plan meets it |
|---|---|
| I. Native toolchains | C++ and CMake only; no new Python, no new scripting language |
| II. Local-first, deterministic core | the fuzz is seeded (3531) and Qt-free; nothing reaches a network |
| III. Modular engines, safe integrations | no product code changes; tests drive existing public entry points |
| IV. Verified MIDI correctness | not touched |
| V. Proportionate, honest verification | each new test has a planted fault that must make it fail; the table names open flows instead of claiming coverage |
| VI. No unsupported claims | "covered" means a test drives the whole flow (checked in each test body); W7-29, W7-57, W7-101 stay open with reasons |
| VII. Provenance, privacy, licence | the table quotes flow ids and short plain descriptions only, not the audit text |
| Studio 2.0 human control | the fuzz proves the propose-only rule: nothing changes the song without the person |

Gate: pass. Re-checked after design: pass.

## Project Structure

### Documentation (this feature)

```text
specs/3531-mg-3531-user-flow-tests/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/user-flows-table.md
└── checklists/requirements.md, checklists/coverage.md
```

### Source Code (repository root)

```text
tests/docs/user_flows/user-flows.tsv          # NEW: 19 rows
tests/docs/user_flows/user_flows.cmake        # NEW: docs.user_flows (add_test when included; script mode checks)
tests/docs/CMakeLists.txt (or the file that includes failure_paths.cmake)  # include the new check beside MG-3532's
tests/core_standalone/propose_change_fuzz_check.cpp   # NEW: core.propose_change_fuzz, core.propose_change_fuzz_planted
tests/core/CMakeLists.txt                     # register both (links mg_mcp)
tests/gui/test_layered_roll_move.cpp          # NEW slot lockedRefusalAddsNoUndoStep (MG_3531_PLANT=phantom)
tests/qt/studio_startup_workspace.cmake       # NEW: studio.startup_workspace script (-DPLANT=held)
tests/qt/CMakeLists.txt                       # register studio.startup_workspace (its planted case runs inside the script)
docs/guides/troubleshooting.md                # two sections (plain and Reference parts, as the file does)
tests/docs/failure_paths/failure-paths.tsv    # S-18 and C-06 name their sections and turn covered
```

**Structure Decision**: tests beside their neighbours (core standalone, gui, qt start tests, docs checks). The planted
runs are separate CTest entries with WILL_FAIL where the program's failure is the expected result, or a planted mode that
itself prints the caught line, following MG-835's README (judged by exit code).

## Kept out of this slice (follow-up tasks)

W7-01, W7-43, W7-47, W7-54, W7-67, W7-106, W7-117, W7-118 with S-19, and W7-57 once MG-1672 changes the product.

## Complexity Tracking

No violations.
