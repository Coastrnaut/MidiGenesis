---

description: "Task list for MG-2369"
---

# Tasks: One validation result on the command line and over MCP, and paging that shows each bar once (MG-2369)

**Input**: Design documents from `specs/2369-mg-2369-extends-mg-201-mcp-end-to-end/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/validate-json.md

**Tests**: requested by the spec (FR-005, FR-006).

## Phase 1: Setup

- [X] T001 Write `RESUME.md` in specs/2369-mg-2369-extends-mg-201-mcp-end-to-end/ (done, next step, commands)

## Phase 2: Foundational

- [X] T002 Create tests/mcp/validate_page_parity_check.cpp with the shared helpers (check(), in-process tool call through `mcp::builtinRegistry()`, CLI run through the platform process helper) and register the program in tests/mcp/CMakeLists.txt (mg_core_tests, links mg_mcp)

## Phase 3: User Story 1 - Same validation result from either route (P1)

**Goal**: `validate --json` equals MCP `mgl.validate`. **Independent Test**: `backlog.r8_096.ac01`.

- [X] T003 [US1] Add `validateDiagnosticsJson` ("path" always, "" when none; "line"/"column" always, 0 when unknown; hint/fixes when present; `mgl::boundDiagnostics(ds, 100)`) and use it only in the `validate --json` branch of src/cli/mgl_cli.cpp
- [X] T004 [US1] Mode `validate CLI CORPUS EXAMPLES WORK` in tests/mcp/validate_page_parity_check.cpp: every corpus and example source plus a generated source with 150 diagnostics; skip by name empty, over-256-KiB and non-UTF-8 sources; compare compact dumps; print counts
- [X] T005 [US1] Planted shape in the same mode: the CLI object with "path" removed where empty (MG-201-era shape) must mismatch at least once; print "planted shape caught"
- [X] T006 [US1] Register `backlog.r8_096.ac01` (PASS_REGULAR_EXPRESSION "validate_page_parity_check: OK validate") in tests/mcp/CMakeLists.txt

## Phase 4: User Story 2 - Paging shows each bar once (P1)

**Goal**: offset paging and bar windows show every item once. **Independent Test**: `backlog.r8_096.ac02`.

- [X] T007 [US2] Mode `paging` in tests/mcp/validate_page_parity_check.cpp: a 12-bar fixture with notes and chords; page score.notes, score.harmony, score.sections at every limit 1..total; walk bar windows of 1, 2, 3 bars for score.notes and score.harmony; each item once, in order, equal to the one-page read; last next_offset -1; offset past total and window past the end give an empty page with -1
- [X] T008 [US2] Planted pagers (repeat: next page at next_offset - 1; skip: next_offset + 1) fed to the same assertions must be caught; register `backlog.r8_096.ac02` (PASS_REGULAR_EXPRESSION "validate_page_parity_check: OK paging") in tests/mcp/CMakeLists.txt

## Phase 5: User Story 3 - AC-3 cited (P3)

- [X] T009 [US3] Run `mcp.ws_stdio_flow` and `mcp.end_to_end` unchanged and record the result in tasks.md notes

## Phase 6: Polish

- [X] T010 Add both tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted); build mg_core_tests and midigenesis; run `^backlog\.r8_096\.ac0[12]$`, `unit.r6_mcp_validate_matches_cli`, `mcp\.`, the cli mgl tests (`^cli\..*mgl|^r6\.mgl`); confirm 0 MCP golden files changed
- [X] T011 Delete RESUME.md in the last commit of MG-2369

## Dependencies

T002 → T003..T006 (US1) and T007..T008 (US2) → T009 → T010 → T011. US1 and US2 share the test file, so they run in order.

## Implementation Strategy

MVP: US1 (the measured gap). US2 adds proof only; US3 cites.

## Implementation notes

- T004: 59 sources compared, 3 skipped by name (empty.mgl, junk_binary.mgl, utf16.mgl). The shared cap keeps 100
  diagnostics and adds one `mgl.too_many_diagnostics` entry (101 in all) on both routes.
- T005/T008 planted faults: the MG-201-era shape mismatches on 24 sources; the repeat and skip pagers are caught. A real
  source revert (validate --json back on the old writer) makes ac01 fail on many_diagnostics.mgl and the empty-path sources.
- T009: `mcp.ws_stdio_flow` (38 s) and `mcp.end_to_end` pass unchanged; `unit.r6_mcp_validate_matches_cli` passes.
- T010: 274 of 277 targeted tests pass; `mcp.stdio_legacy`, `mcp.stdio_modern` and `mcp.tool_catalog_current` fail on
  this branch before this id (evaluate.adherence `baseline` argument from the G095 input already on the branch), not
  from MG-2369; 0 MCP golden files changed by MG-2369.
