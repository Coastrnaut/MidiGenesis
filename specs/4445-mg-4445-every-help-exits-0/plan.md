# Implementation Plan: Every --help prints to the output and exits 0

**Branch**: `feat/specs-done-0101` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The work was done under MG-4144 and is on main (89f1c1d619). This plan names the code and the tests.

## Technical Context

**Language/Version**: C++20 programs, CMake script tests

**Where it is**:

| Part | Place |
|---|---|
| List of commands of `midigenesis`, also used to start them | `cliCommands()` in `src/cli/main.cpp` |
| Commands of `midigenesis_ws` | its own `--help`; program in `src/cli_ws/main.cpp` |
| Commands of `midigenesis_ws studio` | its own catalogue, `studio --help --json` |
| The check | `tests/cli/help_does_nothing.cmake`, registered in `tests/cli/CMakeLists.txt` |

**Testing**: `cli.help_does_nothing` (`midigenesis`), `cli.help_does_nothing_ws`, `cli.help_does_nothing_studio`; each
compares the exit code with 0, the error output with nothing and looks for the usage.

**Constraints**: offline; no provider, key or song of a person is used.

## Constitution Check

No product, test or build file changes, so no principle is touched. Specs have one home: this folder links to the spec of
MG-4144 and copies nothing from it. Passes before and after design.

## Project Structure

```text
specs/4445-mg-4445-every-help-exits-0/
├── spec.md
├── plan.md
├── research.md
├── quickstart.md
├── tasks.md
└── checklists/
```

No data model (no data) and no contract of its own: the public contract, exit code 0, is FR-001.

## Complexity Tracking

None.
