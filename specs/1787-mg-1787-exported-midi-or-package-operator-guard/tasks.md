# Tasks: Export refuses a format that does not match the file name (MG-1787)

**Input**: specs/1787-mg-1787-exported-midi-or-package-operator-guard/ (plan.md, spec.md, research.md, data-model.md, contracts/ws-export-refusal.md)

**Feature CTest regex**: `^backlog\.cap_0300\.ac01_refuse_export_format_not_matching_fi$`; touched area: `^cli\.ws_` and
`^cli\.r6_studio_analyze` (the caller using `--format mid`), plus `^governance\.(interface_index|r6_test_honesty)$`.

**Planted fault**: `cli-ws-export-output` (in the test only): the verdict is fed the outcome the skipped refuse step would leave
(exit 0 and a file at the mismatched name, made by exporting to a matching name and copying it); the verdict must fail on it.

## Phase 1: Setup

- [ ] T001 Create tests/cli/ws_export_extension_guard.cmake (first line `cmake_minimum_required(VERSION 3.25)`) with a `judge(format target rc existed_before bytes_after)` macro and a fresh workspace from `midigenesis_ws create`

## Phase 2: Foundational

- [ ] T002 Add the format extension table to src/cli_ws/ws_cli.cpp near `lowerExt` (line 545): "mid .mid, .midi; mgproj .mgproj; json .json; archive .mgarchive" with `formatForExtension` and `extensionsOf`; replace the guess at line 562 with `formatForExtension` (same results)

## Phase 3: User Story 1 - A wrong extension is refused before anything is written (P1)

**Independent test**: 17 refused cases exit 2 with the target absent or unchanged; 5 accepted cases write.

- [ ] T003 [US1] In `cmdExport` (src/cli_ws/ws_cli.cpp), after the archive name check (line 572) and before `insideDir` (line 575): with `a.has("format")`, refuse a target whose `lowerExt` is not in `extensionsOf(format)` with `ws.cli.usage`, kExitUsage, message per contracts/ws-export-refusal.md
- [ ] T004 [US1] Add one sentence to the export help text (src/cli_ws/ws_cli.cpp ~line 181): "With --format the file name must end with that format's extension."
- [ ] T005 [US1] Fill tests/cli/ws_export_extension_guard.cmake: the 15 mismatched pairs, no extension, `.txt`, the existing-target `--overwrite` case (sha256 before and after), the `--json` case, the 5 accepted names (`take.mid`, `take.midi`, `take.mgproj`, `take.json`, `take.mgarchive`) and the letter-case case `take.MID`, the no-`--format` cases, then the planted `cli-ws-export-output` run that must fail the verdict; print `ws_export_extension_guard: OK`
- [ ] T006 [US1] Register `backlog.cap_0300.ac01_refuse_export_format_not_matching_fi` in tests/cli/CMakeLists.txt inside `if(TARGET midigenesis_ws)` next to `cli.ws_export_compact` (PASS_REGULAR_EXPRESSION `ws_export_extension_guard: OK`, TIMEOUT 300, same ENVIRONMENT)

## Phase 4: Polish

- [ ] T007 [P] State the rule in docs/guides/professional.md where `midigenesis_ws export` is described (or the CLI reference page that lists it); regenerate any generated CLI reference page that holds the help text
- [ ] T008 Run the feature regex and touched-area tests through the test token; add the new test to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it; add an honesty-reasons entry if required

## Dependencies

T001 before T005; T002 before T003; T003 before T005; T005 before T006. T004 and T007 any time after T003.

## Parallel examples

T004 with T005; T007 with T005.

## Implementation strategy

One increment: T001-T008 (about 1.5 h).
