# Tasks: Every --help prints to the output and exits 0

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

Nothing is left to build: no setup and no foundation tasks. The code came with MG-4144. The boxes stay open until an
independent reader confirms them in a written report.

## Phase 1: User Story 1 - Ask any command for its help (P1)

**Goal**: every listed command answers `--help` with its usage and exit code 0.

**Independent test**: the three tests of [quickstart.md](quickstart.md).

- [ ] T001 [US1] Code: the commands of `midigenesis` come from one list that also starts them (FR-001, FR-002), `cliCommands()` in `src/cli/main.cpp`
- [ ] T002 [US1] Test: `cli.help_does_nothing` asks each command of that list, and an unknown command stays exit 2 (FR-001 to FR-003), in `tests/cli/help_does_nothing.cmake`; Passed in gate 42
- [ ] T003 [US1] Test: `cli.help_does_nothing_ws` and `cli.help_does_nothing_studio` ask each command of `midigenesis_ws` and of its studio catalogue (FR-001, FR-002), in `tests/cli/help_does_nothing.cmake`; Passed in gate 42
- [ ] T004 [US1] Reading: a listed command with another exit code makes the check fail and is named (SC-002; decision 494, no planted fault), the `help` macro in `tests/cli/help_does_nothing.cmake`

## Dependencies

None; the four can be read in any order. Log: `.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
