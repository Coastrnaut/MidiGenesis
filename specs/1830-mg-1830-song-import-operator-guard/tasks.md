# Tasks: MG-1830 refuse a header-only plan on import

**CTest regex**: `^backlog\.cap_0326\.ac01_refuse_header_only_plan$`
**Area regex**: `^(test_ws_cli|core\.workspace_legacy_import_standalone|backlog\.cap_0220|cli\.studio)` plus `ctest --preset
agent-ninja-product` (tests/ and CMake files change).

**Planted faults** (local, uncommitted, reverted before any commit; each must make the test fail):
- `planted-cli-ws-import-output` (ledger fail text): remove the `planHasNoSections` refusal in `cmdImport` -> the import succeeds and the
  exit-5 check fails.
- `planted-flag-never-set`: drop the line that sets `planHasNoSections` in the Mgl branch -> same failure.
- `planted-refuse-after-folder`: move the refusal after `fs::create_directories` and do not remove the folder -> the "target absent" check fails.
- `planted-refuse-all-plans`: set the flag for every plan -> the plan-with-a-section import fails.

## Phase 1: Setup

- [x] T001 Merge main into the slot branch; search tests/ for `midigenesis_ws import` (or `runCli({"import"`) of a plan without `SECTION`
  (`grep -rn "\"import\"" tests/workspace_qt tests/cli`) and list any; build Release with the build token

## Phase 2: Foundational

- [x] T002 In include/midigenesis/workspace/legacy_import.h add to `LegacyRead`: `bool planHasNoSections = false;  // MG-1830: the plan
  compiled with mgl.compile.no_sections (MGL only)` ("in memory only; never stored")
- [x] T003 In src/workspace/legacy_import.cpp Mgl branch, after `compile` succeeds (line 220): set `r.planHasNoSections = true` when any
  `compiled.diagnostics` entry has code `mgl.compile.no_sections`

## Phase 3: User Story 1 - Refuse (P1)

**Independent test**: header-only plan refused with exit 5 and the code; target absent; a plan with a section still imports.

- [x] T004 [US1] In src/cli_ws/ws_cli.cpp `cmdImport`, right after `primary = std::move(r).take();` (line 1033): `if
  (primary->planHasNoSections) return refuse(c, {"ws.import.plan", "the plan has no sections and was not imported
  (mgl.compile.no_sections): add at least one SECTION line"});` (exit 5 through `exitCodeFor`, before the journal read and the folder)
- [x] T005 [US1] Create tests/workspace_qt/test_ws_cli_header_only.cpp (Qt test, `runCli` as tests/workspace_qt/test_ws_cli.cpp:39), slot
  `refuseHeaderOnlyPlan`: write `h.mgl` = "MGL 1\nCOMPOSITION \"H\"\nKEY A_MINOR\nTEMPO 120\n"; `import h.mgl --into A`: exit 5, stderr
  contains `mgl.compile.no_sections` and `ws.import.plan`, A does not exist; same with an existing empty folder B: B still exists and is
  empty; same with `--journal` of a valid journal: exit 5; `s.mgl` = a copy of examples/morning_canon.mgl (a full plan with sections) imports with exit 0;
  `h.mgl` header lines are taken from the top of that example so only the sections differ
- [x] T006 [US1] Register in tests/workspace_cli.cmake: `mg_add_qtest(mg_qt_tests test_ws_cli_header_only
  workspace_qt/test_ws_cli_header_only.cpp)`, link `mg_ws_cli`, `add_test(NAME backlog.cap_0326.ac01_refuse_header_only_plan COMMAND
  mg_qt_tests test_ws_cli_header_only refuseHeaderOnlyPlan)` with TIMEOUT 300 and the offscreen ENVIRONMENT of lines 13-15

## Phase 4: Polish

- [x] T007 [P] docs/cli/README.md: the header-only plan refusal of `midigenesis_ws import` (MG-1830)
- [x] T008 Fix any test found in T001 by adding a section to its plan (or report it if it must stay header-only)
- [x] T009 (decision 494: planted runs not made) Run the CTest regex, the area regex and `ctest --preset agent-ninja-product` through the test token; apply each planted fault,
  confirm the test fails, revert
- [x] T010 Report; note the shared `cmdImport` and Mgl-branch lines with MG-1829, MG-1831 and MG-1607

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T008 -> T009 -> T010; T007 any time after T004.

## Strategy

MVP is US1. About 1 h; no split. Offline, temporary folders only; no provider, no spend; stored projects unchanged.
