# Tasks: One rule for a repeated option on every command line

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/repeated-option.md](contracts/repeated-option.md)

**Tests**: requested by the acceptance (`backlog.cap_0232.ac04_repeated_option_rule`).

## Phase 1: Setup

- [X] T001 Add the test registration `backlog.cap_0232.ac04_repeated_option_rule` (script `tests/cli/repeated_option_rule.cmake`, EXE midigenesis, WS midigenesis_ws) in `tests/cli/CMakeLists.txt`

## Phase 2: Foundational

- [X] T002 Add `repeatable` to `OptionTable`, `firstRepeatedOption(args, from, repeatable)` and `repeatedOptionMessage(name, command)` in `src/cli/option_table.h`; `parseOptions` refuses a repeated option that is not in `repeatable` (value options, flags; `--help` exempt); the message names only the option, never a value

## Phase 3: User Story 1 - A typed-twice option never chooses silently (P1)

**Independent test**: one repeated option per program exits 2 naming it; `--brief` and `--prompt` too; the named output file is absent.

- [X] T003 [US1] Write the refused cases of `tests/cli/repeated_option_rule.cmake`: `midigenesis generate --tempo` twice, `generate --prompt` twice, `analyze --brief` twice, `adherence --prompt` twice and `--brief` twice, `judge flip --set` twice, `midigenesis_ws info --json --json`, `midigenesis_ws studio theory key --json --json`, `midigenesis_ws studio theory key --mode a --mode a` (same values), `midigenesis_ws factory cells --run A --run B`; each exits 2, names the option, and the `--out` file of the line does not exist (SC-003); `--help --help` still prints the help (FR-006)
- [X] T004 [US1] Call `firstRepeatedOption` at the front door of `src/cli/main.cpp` for every command (front-door repeatable list: `factory record event --file`; `factory parity --catalogue --status --profile --overrides --reason-map --prints`)
- [X] T005 [P] [US1] Call it at the start of the option loop of `src/cli/factory_batch_cli.cpp` (no repeatable option)
- [X] T006 [P] [US1] In `src/cli/studio/studio_core.cpp`, after the row is known and before anything opens, refuse an option in `Parsed::repeated` that `repeatableOptions(row)` does not list, with code `studio.usage.repeated_option` (exit 2)

## Phase 4: User Story 2 - Documented lists keep working (P2)

**Independent test**: `library --root` twice and a studio list option twice give no repeated-option refusal.

- [X] T007 [US2] Add the accepted cases to `tests/cli/repeated_option_rule.cmake`: `midigenesis_ws library list --root A --root B` and `midigenesis_ws studio range gate --set X --set Y` (no "more than once" in the output)
- [X] T008 [P] [US2] Add `repeatableOptions(row)` in `src/cli/studio/studio_catalog.{h,cpp}`: options whose parameter type is `array`, plus `compile-seed` where the schema has `compile_seeds`
- [X] T009 [P] [US2] Mark `--root` repeatable in the library tables of `src/cli_ws/ws_cli.cpp` and `--file` in the record table of `src/cli/factory_cli.cpp`

## Phase 5: Polish

- [X] T010 State the rule and list the repeatable options outside the studio in `docs/cli/README.md` (FR-007)
- [X] T012 Build Release and run the feature test plus the CLI, workspace CLI and studio suites; fix any test that relied on a repeated option

## Dependencies

T002 before T004-T006 and T009. T008 before T006. Tests (T003, T007) are written before the code they check.

## Parallel example

T005, T006 + T008 and T009 touch different files and can be written side by side after T002.

## Implementation strategy

US1 alone delivers the rule; US2 keeps the documented lists working and must land in the same change so nothing breaks.

- Deferred (not a task of this branch): the `tests/test-audit.tsv` row comes from the lead's census regeneration (`mg_repo_check test-audit --write` on the release census); owner rule 2026-12-19, minimal builds and own tests, leaves it to the gate.

## Converge 2026-12-19

Assessed the code against spec, plan and tasks after the targeted build: no unbuilt work; nothing appended.
