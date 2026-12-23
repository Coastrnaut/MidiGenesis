# Tasks: Export refuses a format that does not match the file name (MG-1787)

**Input**: specs/1787-mg-1787-exported-midi-or-package-operator-guard/ (plan.md, spec.md, research.md, data-model.md, contracts/ws-export-refusal.md)

**Feature CTest regex**: `^backlog\.cap_0300\.ac01_refuse_export_format_not_matching_fi$`; touched area: `^cli\.ws_` and
`^cli\.r6_studio_analyze` (the caller using `--format mid`), plus `^governance\.(interface_index|r6_test_honesty)$`.

**Planted fault**: `cli-ws-export-output` (in the test only): the verdict is fed the outcome the skipped refuse step would leave
(exit 0 and a file at the mismatched name, made by exporting to a matching name and copying it); the verdict must fail on it.

## Phase 1: Setup

- [x] T001 Create tests/cli/ws_export_extension_guard.cmake (first line `cmake_minimum_required(VERSION 3.25)`) with a `judge(format target rc existed_before bytes_after)` macro and a fresh workspace from `midigenesis_ws create`
  Note: Done: tests/cli/ws_export_extension_guard.cmake with judge() and a fresh workspace (commit 66763c0b96).

## Phase 2: Foundational

- [x] T002 Add the format extension table to src/cli_ws/ws_cli.cpp near `lowerExt` (line 545): "mid .mid, .midi; mgproj .mgproj; json .json; archive .mgarchive" with `formatForExtension` and `extensionsOf`; replace the guess at line 562 with `formatForExtension` (same results)
  Note: Done: src/cli_ws/ws_cli.cpp formatExtensions() table, formatForExtension, extensionsOf; the guess uses the table.

## Phase 3: User Story 1 - A wrong extension is refused before anything is written (P1)

**Independent test**: 17 refused cases exit 2 with the target absent or unchanged; 5 accepted cases write.

- [x] T003 [US1] In `cmdExport` (src/cli_ws/ws_cli.cpp), after the archive name check (line 572) and before `insideDir` (line 575): with `a.has("format")`, refuse a target whose `lowerExt` is not in `extensionsOf(format)` with `ws.cli.usage`, kExitUsage, message per contracts/ws-export-refusal.md
  Note: Done: ws_cli.cpp:592-600, after the archive check and before any disk access; ws.cli.usage, exit 2, message per contracts/ws-export-refusal.md.
- [x] T004 [US1] Add one sentence to the export help text (src/cli_ws/ws_cli.cpp ~line 181): "With --format the file name must end with that format's extension."
  Note: Done: ws_cli.cpp:182 help line.
- [x] T005 [US1] Fill tests/cli/ws_export_extension_guard.cmake: the 15 mismatched pairs, no extension, `.txt`, the existing-target `--overwrite` case (sha256 before and after), the `--json` case, the 5 accepted names (`take.mid`, `take.midi`, `take.mgproj`, `take.json`, `take.mgarchive`) and the letter-case case `take.MID`, the no-`--format` cases, then the planted `cli-ws-export-output` run that must fail the verdict; print `ws_export_extension_guard: OK`
  Note: Done: 15 mismatched pairs plus take and take.txt (17 refused), existing keep.mgproj unchanged, --json envelope (code and message), accepted take.mid, take.MIDI (letter case and .midi), take.v2.mid, take.mgproj, take.json, take.mgarchive, the no --format guess path, planted cli-ws-export-output. 2026-12-22 fix: the --json refusal is checked by its message field.
- [x] T006 [US1] Register `backlog.cap_0300.ac01_refuse_export_format_not_matching_fi` in tests/cli/CMakeLists.txt inside `if(TARGET midigenesis_ws)` next to `cli.ws_export_compact` (PASS_REGULAR_EXPRESSION `ws_export_extension_guard: OK`, TIMEOUT 300, same ENVIRONMENT)
  Note: Done: tests/cli/CMakeLists.txt:1071-1076 inside if(TARGET midigenesis_ws), PASS ws_export_extension_guard: OK, TIMEOUT 300, same ENVIRONMENT.

## Phase 4: Polish

- [x] T007 [P] State the rule in docs/guides/professional.md where `midigenesis_ws export` is described (or the CLI reference page that lists it); regenerate any generated CLI reference page that holds the help text
  Note: Done: the rule is stated in docs/cli/README.md (the CLI reference row of midigenesis_ws export, line 4094). docs/guides/professional.md mentions the command without its options, so it was left as is. No generated reference page holds the midigenesis_ws help text.
- [x] T008 Run the feature regex and touched-area tests through the test token; add the new test to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it; add an honesty-reasons entry if required
  Note: Done 2026-12-22: the test runs in the Release suite (tests/cli, not a core test), so no core-step-dropped-tests.tsv row; honesty-reasons.json entry ws-export-extension-guard-mg1787 added (governance.r6_test_honesty: 0 defects); the guard passes when run directly after the --json fix.

## Dependencies

T001 before T005; T002 before T003; T003 before T005; T005 before T006. T004 and T007 any time after T003.

## Parallel examples

T004 with T005; T007 with T005.

## Implementation strategy

One increment: T001-T008 (about 1.5 h).
