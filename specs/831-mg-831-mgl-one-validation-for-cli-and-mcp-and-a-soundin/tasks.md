---

description: "Task list for MG-831 (R6-255): one MGL validation for CLI and MCP, and a sounding PICKUP"

---

# Tasks: MGL one validation for CLI and MCP, and a sounding PICKUP

**Input**: Design documents from `specs/831-mg-831-mgl-one-validation-for-cli-and-mcp-and-a-soundin/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/mgl-validate.md, quickstart.md

**Tests**: required (preamble S5, test-first). Each test task is written and shown failing before the implementation it guards.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Copy the RP-178 area-4 mistake plans byte-exact (all `err/*.mgl` except the 2.6 MB `huge_themes.mgl`) from the research worktree's `out/rp178/area4/err/` into `tests/r6/mgl_parity/corpus/` and write `tests/r6/mgl_parity/SOURCES.md` (origin, audit commit, sha256 per file, why huge_themes is left out)
- [X] T002 Add `tests/r6/mgl_parity/corpus/** -text` to `.gitattributes` so CRLF, CR-only, BOM, UTF-16 and binary inputs stay byte-exact

## Phase 2: Foundational

- [X] T003 Re-run `cmake --preset windows-msvc` after each CMake change (CMAKE_SUPPRESS_REGENERATION is ON); no Debug, no core presets (B6)

## Phase 3: User Story 1 - One validation answer for the CLI and MCP (Priority: P1) MVP

**Goal**: `mgl.validate` in both MCP hosts returns the CLI's verdict and diagnostics.
**Independent Test**: `unit.r6_mcp_validate_matches_cli`.

### Tests for User Story 1

- [X] T004 [US1] Write `tests/r6/mgl_parity/parity_check.cpp` (program `r6_mcp_validate_parity`): sources = corpus + `mgl` blocks of docs/mgl/grammar.md and docs/mgl/model-reference.md starting `MGL 1` + docs/samples/morning_canon.mgl + one generated source over 262144 characters; run `midigenesis mgl validate FILE` (exit code, stderr lines) and `tools/call mgl.validate` over stdio on `midigenesis_mcp` and, when given, `midigenesis_ws_mcp --workspace <work>/ws` in batches of at most 40 calls per process; assert US1-1 (huge_sections: ok:false, error `mgl.arr.too_many_tracks` at the CLI line), US1-2/US1-3/US1-4 (ok == (exit == 0); sorted `formatDiagnostic` strings built from MCP severity, code, message, path, line, column, hint equal the sorted CLI lines), US1-5 (empty, invalid UTF-8, oversize: MCP `isError`, never ok:true; CLI non-zero for empty and invalid UTF-8), US1-6 (`tools/list` description of `mgl.validate` names `midigenesis mgl validate` and compile stages), corpus >= 53 files and >= 10 guide examples; print `r6_mcp_validate_parity: OK sources=N hosts=H`
- [X] T005 [US1] Register `unit.r6_mcp_validate_matches_cli` in tests/mcp/CMakeLists.txt (`mg_test_program(mg_core_tests r6_mcp_validate_parity ...)`, args: CLI exe, corpus dir, repo root, work dir, `midigenesis_mcp`, `midigenesis_ws_mcp` when MIDIGENESIS_BUILD_QT with Qt bin on PATH; PASS regex, TIMEOUT 300); build and show it fails on the unfixed code (huge_sections ok:true)

### Implementation for User Story 1

- [X] T006 [US1] `src/cli/mgl_cli.cpp` `cmdValidate`: read the file and call `mgl::checkPlan(text)`; print its diagnostics; exit 4 (or the class of the load diagnostics) when no document, `cliExitCode(preview diagnostics)` when the preview fails; keep `--lint [--json]` output
- [X] T007 [US1] `src/mcp/mgl_tools.cpp`: `runValidate` calls `mgl::checkPlan(source)`, `ok = check.ok()`; `diagnosticsJson` writes `hint` when non-empty; `kDiagnosticsSchema` gains optional `"hint":{"type":"string"}`; new `mgl.validate` description per plan D1
- [X] T008 [US1] Regenerate `docs/mcp/tool-catalog.md` (`midigenesis_mcp --print-catalog`) and the MCP interop catalogue through `python -I scripts/update_goldens.py --reason "MG-831 ..." --class mcp,pins` from a clean tree; list changed files
- [X] T009 [US1] Run `unit.r6_mcp_validate_matches_cli`, `mcp.tool_catalog_current` and the `^mcp\.`/`^cli\.mgl_` tests; all pass

## Phase 4: User Story 2 - A pickup that sounds (Priority: P2)

**Goal**: the reference pickup example sounds a pickup note; a silent pickup is warned.
**Independent Test**: `core.r6_mgl_pickup_sounds`, `docs.r6_model_reference_pickup`.

### Tests for User Story 2

- [X] T010 [P] [US2] Write `tests/r6/mgl_parity/pickup_check.cpp` (program `r6_mgl_pickup_sounds`): US2-1 (compile `pickup_melody` from `mgl::modelExamples()` at seeds 1, 7, 42: >= 1 note before the first downbeat tick, first note before it, no `mgl.compile.pickup_empty`), US2-2 (PICKUP without bar-0 note: exactly one warning in compile and `checkPlan`, ok true; CLEAR-only bar-0 PATCH still warns), US2-3 (bar-0 PATCH NOTE: no warning, a note in the pickup), US2-4 (no PICKUP: no warning); print `r6_mgl_pickup_sounds: OK`
- [X] T011 [P] [US2] Write `tests/r6/mgl_parity/reference_check.cpp` (program `r6_model_reference_pickup`): US2-5 (docs/mgl/model-reference.md equals `mgl::modelReference()` LF-normalised; `### pickup_melody` block has `PATCH TRACK MELODY BAR 0` and `NOTE ... AT BAR 0`; rules mention `mgl.compile.pickup_empty`; the block from the doc compiles with a note before the first downbeat); print `r6_model_reference_pickup: OK`
- [X] T012 [US2] Register `core.r6_mgl_pickup_sounds` and `docs.r6_model_reference_pickup` in tests/mgl/CMakeLists.txt (mg_core_tests, PASS regex, TIMEOUT 300); build and show both fail before T013-T015

### Implementation for User Story 2

- [X] T013 [US2] Add `include/midigenesis/mgl/pickup.h` and `src/mgl/pickup.cpp` (`pickupEmptyDiagnostics(const Document&)`, warning `mgl.compile.pickup_empty`, path `/pickup`) and list it in the mgl sources of src/CMakeLists.txt
- [X] T014 [US2] Call it in `src/mgl/compiler.cpp` and `src/mgl/preview.cpp` after `directiveNoEffectDiagnostics`
- [X] T015 [US2] Rewrite `pickup_melody` and add the PICKUP rule line in `src/mgl/examples.cpp`; update the `document.pickup` note in `src/mgl/coverage.cpp`; regenerate `docs/mgl/model-reference.md` (`midigenesis mgl examples --out`) and `docs/mgl/coverage-matrix.md` (`midigenesis mgl coverage --out`)
- [X] T016 [US2] Run the two US2 tests, `cli.mgl_examples_drift`, `cli.mgl_coverage_drift` and `^(core|unit)\.mgl`; re-pin any golden that changed through `scripts/update_goldens.py` with a reason and list it

## Phase 5: Polish and cross-cutting

- [X] T017 Merge main (commit at once), Release build, test-count check `ctest --preset windows-msvc-release -N -R "^(unit\.r6_mcp_validate_matches_cli|core\.r6_mgl_pickup_sounds|docs\.r6_model_reference_pickup)"` = 3, run the named tests with the escaped R6RX
- [X] T018 Full Release ctest `-j 8` below-normal; rerun load timeouts alone; known main failures (governance.round6_migration, ledger_extend*_negative, round6_bootstrap, ledger_extend_round6, final_reconcile) reported, not fixed; core-release build/tests skipped (B6, the gate covers); `governance.r6_pin_manifest` green
- [X] T019 Write `.autonomy/evidence/MG-831/mgl-parity.md` (commands, exit codes, log sha256, revision, changed goldens) with the logs beside it
- [X] T020 Checklist count 0 (`grep -c "\- \[ \]" specs/831-*/checklists/*.md`), slot clean, P9 report

## Dependencies

- Phase 1 -> T004/T005 (corpus). US1 and US2 touch disjoint source files except src/CMakeLists.txt (US2 only) and the tests
  CMake files (different areas); US2 can proceed in parallel with US1 after Phase 2. T008 after T007; T016 after T015;
  Phase 5 after both stories.

## Parallel examples

- T010 and T011 (different files). T006 and T007 (CLI vs MCP files).

## Implementation strategy

MVP = US1 (the major finding F4-01). Then US2. One scoped WIP commit per phase.
