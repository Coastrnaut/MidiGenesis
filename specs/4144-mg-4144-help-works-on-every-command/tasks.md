---
description: "Task list for MG-4144: asking for help never does anything else"
---

# Tasks: Asking for help never does anything else

**Input**: `specs/4144-mg-4144-help-works-on-every-command/` (spec.md, plan.md, research.md, data-model.md, contracts/help.md)

**Tests**: required. Plants are patches in `C:/GIT/MidiGenesis-tmp/w-4868/plants/` and are never committed.

## Phase 1: Setup

- [ ] T001 Check in the ledger that MG-3750 is built, and read `tests/cli/help_output.cmake`, which stays as it is

## Phase 2: Foundational

- [ ] T002 Add `takeHelp` in `include/midigenesis/core/help_request.h` and check it in `tests/core_standalone/help_request_check.cpp` (first, last and middle place, twice, `-h` as a value), registered as `core.help_request` in `tests/core/CMakeLists.txt` (FR-001, FR-003)

## Phase 3: User Story 1 - help never starts, stops or changes anything (P1, MVP)

**Goal**: FR-001..FR-003. **Independent test**: `ctest -R "^cli.help_does_nothing"`

- [ ] T003 [US1] Write `tests/cli/help_does_nothing.cmake`: names and verbs from `midigenesis --help` and `midigenesis_ws --help`, `--help` and `-h` at several places, made-up files, a folder with a `run.json`; exit 0, empty error channel, a usage that names the command, the same files and bytes; registered as `cli.help_does_nothing` and `cli.help_does_nothing_ws` in `tests/cli/CMakeLists.txt`
- [ ] T004 [US1] In the same script, each command of `studio --help --json` with `--help` and an output path (`cli.help_does_nothing_studio`), and the other programs (`cli.help_does_nothing_programs`)
- [ ] T005 [US1] Give each command with a parser of its own a usage writer, declared in `src/cli/command_usage.h`: `src/cli/{lifecycle_cli,lanes_cli,memory_cli,revision_cli,recipes_cli,nollm_cli,judge_cli,listen_cli,target_cli,adherence_cli,tension_rank_cli,seam_preview_cli,mgl_cli,envelope_cli,review_stdio_cli,factory_cli,factory_post_cli}.cpp`
- [ ] T006 [US1] Ask `takeHelp` first in `main` of `src/cli/main.cpp`
- [ ] T007 [P] [US1] The same in `run` of `src/cli_ws/ws_cli.cpp` and in `run` of `src/cli/studio/studio_core.cpp`
- [ ] T008 [P] [US1] The same in `src/mcp/main.cpp`, `src/cli_ws/mcp_main.cpp`, `src/visualhost/main.cpp` and `src/gui/main.cpp`, with the usage on standard output
- [ ] T009 [P] [US1] The same in `tools/ledger/main.cpp`, `tools/evidence/cli.cpp` and `tools/repo_check/main.cpp`

## Phase 4: User Story 2 - a mistyped option of a run is refused (P1)

**Goal**: FR-004. **Independent test**: `ctest -R "^cli.experiment_lifecycle$"`

- [ ] T010 [US2] Extend `tests/cli/lifecycle_cli.cmake`: an unknown option for each verb, a missing value and a repeated option end with exit 2 and name the option; `cancel W --dry-run` leaves W as it was
- [ ] T011 [US2] Read the options of each verb in `src/cli/lifecycle_cli.cpp` with `cli::parseOptions` and a table for each verb

## Phase 5: User Story 3 - the list of commands is complete (P2)

**Goal**: FR-005. **Independent test**: `ctest -R "^cli.help_does_nothing$"`

- [ ] T012 [US3] Check in `tests/cli/help_does_nothing.cmake` that every row of the table in `src/cli/main.cpp` stands in `midigenesis --help`
- [ ] T013 [US3] Put all commands into one table in `src/cli/main.cpp`, read by the dispatcher, the general help and the help of a command; add lines for `recipes` and `nollm`, and their verbs to `tests/cli/studio/audit/coverage-map.json` and `tests/governance/interface_index/map.json`

## Phase 6: User Story 4 - long results can be read by line-based tools (P3)

**Goal**: FR-006. **Independent test**: `ctest -R "^cli.short_json_lines$"`

- [ ] T014 [US4] Write `tests/cli/short_json_lines.cmake`: a made-up chart with at least 300 notes; the four commands print no line above 4096 bytes, the JSON equals the `--out` file, which is one line; a short result stays one line; registered in `tests/cli/CMakeLists.txt`
- [ ] T015 [US4] Add `printJson` in `src/cli/json_lines.h` and use it for standard output in `cmdOccurrences` and `writeOrPrint` of `src/cli/main.cpp` and in `src/cli/chart_identity_cli.cpp`; compare JSON values instead of bytes where `tests/cli/occurrence_lock.cmake` compares standard output with the file

## Phase 7: Polish

- [ ] T016 [P] State the rule and the changed exit codes in `docs/cli/README.md` (FR-008)
- [ ] T017 Run the plants, each turns its test red (SC-002): P4144-1-lifecycle-own-parser and P4144-2-one-usage-exits-2 and P4144-3-command-not-listed → `cli.help_does_nothing`; P4144-4-ws-asks-late → `cli.help_does_nothing_ws`; P4144-5-studio-help-as-value → `cli.help_does_nothing_studio`; P4144-6-mcp-help-late → `cli.help_does_nothing_programs`; P4144-7-lifecycle-stores-unknown → `cli.experiment_lifecycle`; P4144-8-one-long-line → `cli.short_json_lines`; P4144-9-h-value-is-help → `core.help_request`
- [ ] T018 Renew the generated lists (`tests/resources/generated/reference/cli/studio-action-audit.*`, `tests/resources/generated/reference/interfaces/interface-index.json`) with `cmake/regen_generated.cmake` in a last commit of their own

## Dependencies

T002 → T006..T009. T005 → T006, T013. T011 and T006 are independent: each alone keeps `lifecycle cancel W --help` from cancelling. T013 → T012, T018.

## Parallel example

T007, T008 and T009 can be written beside each other after T002.

## Implementation strategy

US1 and US2 are the MVP: they end the harm. US3 and US4 follow in the same part.
