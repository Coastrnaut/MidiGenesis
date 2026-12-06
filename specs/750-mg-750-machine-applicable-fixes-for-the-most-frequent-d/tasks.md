# Tasks: Machine-applicable fixes for the most frequent MGL diagnostics (MG-750)

**Input**: spec.md, plan.md, data-model.md, contracts/mgl-fixits.md, research.md, quickstart.md
**Tests**: required (test-first): `core.r6_mgl_fixits`, `core.r6_mgl_fixits_no_new_errors`, `cli.r6_mgl_validate_fix_json`

## Phase 1: Setup

- [X] T001 Capture the pre-feature golden outputs of `midigenesis mgl validate --json` for three plans without a fixable diagnostic (a valid R6-004 song, a plan with `mgl.sem.unknown_chord`, a plan with a warning only) into tests/r6/mgl/fixits/golden/ (built before any MG-750 source change)

## Phase 2: Foundational

- [X] T002 `FixEdit` ("text form {start, end, replacement} or JSON form {pointer, value}; exactly one form"), `Fix` ("rationale: one line, edits: at least one") and `Diagnostic::fixes` (default empty) in include/midigenesis/mgl/diagnostic.h
- [X] T003 include/midigenesis/mgl/fixits.h and src/mgl/fixits.cpp skeleton: `fixedCodes`, `computeFix`, `attachFixes`, `applyFix` (errors `fix.overlap`, `fix.range`, `fix.form`), `applyFixJson`, `fixesToJson`; reconfigure

## Phase 3: User Story 1 - fixes offered (P1)

**Independent test**: core.r6_mgl_fixits

- [X] T004 [US1] tests/r6/mgl/fixits/fixit_seeds.h (at least 20 plans per covered code: MG-735 `seedInstance` variants for structural codes, deterministic misspellings of real names for nearest-name codes) and tests/r6/mgl/fixits/fixits_check.cpp; register `core.r6_mgl_fixits` in tests/core/CMakeLists.txt: unknown engine fix replaces exactly the word (US1-1), unclosed block (US1-2), duplicate name (US1-3), no fix without a candidate or fixer (US1-4), checkPlan never changes the text (US1-5), JSON input pointer fix, determinism, >= 95% offered per code, results.json compared (or written with --write)
- [X] T005 [US1] Nearest-name strategies (unknown_engine, unknown_reference, unknown_scale, unknown_instrument, unknown_role, unknown_param, parse.bad_enum) in src/mgl/fixits.cpp
- [X] T006 [US1] Structural strategies (duplicate_name, unclosed_block, missing_header, duplicate_statement, param_range, sem.range, channel_conflict) in src/mgl/fixits.cpp
- [X] T007 [US1] `checkPlan` attaches fixes after `boundDiagnostics` in src/mgl/editor.cpp

## Phase 4: User Story 2 - every fix is safe (P1)

**Independent test**: core.r6_mgl_fixits_no_new_errors

- [X] T008 [US2] tests/r6/mgl/fixits/fixits_no_new_errors_check.cpp, registered as `core.r6_mgl_fixits_no_new_errors`: every offered fix applied alone removes its diagnostic at that place and the error code set after is a subset of the one before minus the fixed code (US2-1); per-code offered rate >= 95% (US2-2); planted overlapping and out-of-range fixes refused with the text unchanged (US2-3)

## Phase 5: User Story 3 - every surface (P2)

**Independent test**: cli.r6_mgl_validate_fix_json

- [X] T009 [US3] tests/r6/mgl/fixits/validate_fix_json.cmake registered as `cli.r6_mgl_validate_fix_json` in tests/cli/CMakeLists.txt: legacy validate --json carries `fixes` (US3-1); MCP `mgl_validate` through the stdio server `midigenesis_mcp` (`tools/call`, as tests/cmake/mcp_stdio_test.cmake) carries the same value (US3-2); studio plan diagnostics carry it (US3-3); the golden plans of T001 are byte-identical (US3-4); prints `skip:` when midigenesis_ws is absent
- [X] T010 [US3] Serialise with `fixesToJson` (only when non-empty) in src/cli/mgl_cli.cpp, src/mcp/mgl_tools.cpp (schema: optional `fixes`) and src/cli/studio_plan.cpp
- [X] T011 [US3] Regenerate docs/mcp/tool-catalog.md and any MCP schema pins the schema change touches

## Phase 6: Polish & evidence

- [X] T012 Contract copy docs/lab/engineering/rounds/round6/contracts/mgl-fixits.md; results.json committed; pins-manifest classes for the new fixtures (`cmake -DCLASS=pins -P cmake/goldens_update.cmake`); honesty entry for validate_fix_json.cmake
- [X] T013 Build, `ctest -R "^(core\.r6_mgl_fixits|core\.r6_mgl_fixits_no_new_errors|cli\.r6_mgl_validate_fix_json)$"` (3 tests), `^(governance|docs)\.` green; evidence under .autonomy/evidence/MG-750/

## Dependencies

T001 → T002 → T003 → (T004 → T005 → T006 → T007) → T008 → (T009 → T010 → T011) → T012 → T013.

## Parallel examples

T004, T008 and T009 are separate files and can be written together after T003.

## Implementation strategy

MVP = US1 (fix data, fixers, attach); then the safety test (US2) and the surfaces (US3).
