# Tasks: MG-1831 import errors name the place and a missing file

**CTest regex**: `^backlog\.cap_0327\.ac0[12]_` (`ac01_show_mgl_import_error_line_column`, `ac02_show_missing_import_path_not_found`)
**Area regex**: `^(test_ws_cli|core\.workspace_legacy_import_standalone|r6\.studio|cli\.studio)` plus `ctest --preset agent-ninja-product`
(tests/ and CMake files change).

**Planted faults** (local, uncommitted, reverted before any commit; each must make its test fail):
- `planted-cli-ws-import-output-ac01` (ledger fail text): restore `d.code + ": " + d.message` in `planError` -> ac01 fails (no `3:` place, no
  hint).
- `planted-no-hint`: drop the hint (`d.hint.clear()` before formatting) -> ac01 fails on `(hint:`.
- `planted-cli-ws-import-output-ac02` (ledger fail text): remove the source-file check in `cmdImport` -> ac02 fails (unknown extension gives
  `ws.import.format` exit 2; `.mgl` gives `ws.import.read`).
- `planted-journal-unchecked`: check only the positional source -> ac02's journal case fails.

## Phase 1: Setup

- [ ] T001 Merge main into the slot branch; build Release with the build token; run `midigenesis_ws import` by hand on a plan with
  `KEY Z_MINOR` on line 3 to confirm the bad-enum error carries a location and a hint (if not, pick another parse error from
  src/mgl/parser.cpp that passes a hint, such as line 743's `mgl.parse.bad_enum` call)

## Phase 2: User Story 1 - Place and hint (P1)

**Independent test**: a parse error and a compile error each show `line:column:` and the hint.

- [ ] T002 [US1] In src/workspace/legacy_import.cpp `planError` (lines 206-214) replace `d.code + ": " + d.message` with
  `mgl::formatDiagnostic(d)`; keep the 5-error limit, the "; " join, the prefix and the code `ws.import.plan`
- [ ] T003 [US1] Create tests/workspace_qt/test_ws_cli_import_messages.cpp (Qt test, `runCli` as tests/workspace_qt/test_ws_cli.cpp:39),
  slot `mglErrorPlace`: write a plan whose line 3 is `KEY Z_MINOR` (from T001); `import p.mgl --into A`: exit 5, stderr matches
  `3:[0-9]+: error mgl.parse.` and contains `(hint: `; a second plan with a compile-step error (copy examples/morning_canon.mgl and add
  an error that parses but fails compile, chosen in T001) shows `[0-9]+:[0-9]+: error` when the diagnostic has a location, else the plan-path
  form `/<path>: error` (spec Edge Cases); a plan line
  with a control character (`\x1b`) shows it escaped, not raw
- [ ] T004 [US1] Register in tests/workspace_cli.cmake: `mg_add_qtest(mg_qt_tests test_ws_cli_import_messages
  workspace_qt/test_ws_cli_import_messages.cpp)`, link `mg_ws_cli`, `add_test(NAME backlog.cap_0327.ac01_show_mgl_import_error_line_column
  COMMAND mg_qt_tests test_ws_cli_import_messages mglErrorPlace)` with TIMEOUT 300 and the offscreen ENVIRONMENT of lines 13-15

## Phase 3: User Story 2 - Missing path (P1)

**Independent test**: three missing paths give exit 3 with `ws.cli.not_found`; no folder is made.

- [ ] T005 [US2] In src/cli_ws/ws_cli.cpp `cmdImport` after the seed block (line 1002): for `a.positional[0]` (when present) and
  `a.get("journal")` (when given), `if (!fs::is_regular_file(pathFromUtf8(p), ec)) return refuse(c, {"ws.cli.not_found", "'" + p + "' does
  not exist or is not a file; nothing was created"}, kExitIo);`
- [ ] T006 [US2] Add slot `missingPathNotFound` to tests/workspace_qt/test_ws_cli_import_messages.cpp: `import missing.mgl --into A`,
  `import missing.xyz --into B`, `import missing --into C`, `import --journal missing.jsonl --into D` and an existing folder as the source:
  each exit 3, stderr contains `ws.cli.not_found` and the path, the target does not exist
- [ ] T007 [US2] Register `add_test(NAME backlog.cap_0327.ac02_show_missing_import_path_not_found COMMAND mg_qt_tests
  test_ws_cli_import_messages missingPathNotFound)` in tests/workspace_cli.cmake with the same properties

## Phase 4: Polish

- [ ] T008 [P] docs/cli/README.md: the place form of plan errors and the not-found refusal of `midigenesis_ws import` (MG-1831)
- [ ] T009 Run the CTest regex, the area regex and `ctest --preset agent-ninja-product` through the test token; apply each planted fault,
  confirm its test fails, revert
- [ ] T010 Report; note the shared `cmdImport` and Mgl-branch lines with MG-1829, MG-1830 and MG-1607

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T009 -> T010; US1 and US2 are independent after T001; T008 any time.

## Strategy

MVP is US1 or US2 (each alone meets one AC). About 1.5 h; no split. Offline, temporary folders only; no provider, no spend; stored projects
unchanged.
