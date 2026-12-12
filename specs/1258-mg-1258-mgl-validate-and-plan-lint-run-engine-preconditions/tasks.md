# Tasks: MGL validate and plan lint run the engine preconditions (MG-1258)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/validation.md, quickstart.md

## Phase 1: Setup

- [X] T001 Read the shared validation `mgl::checkPlan` in src/mgl/editor.cpp and the compile options in include/midigenesis/mgl/compiler.h; note where the preview result and merged diagnostics are filled

## Phase 2: Foundational

- [X] T002 Add the engine stage to `checkPlan` in src/mgl/editor.cpp: only when `preview->ok` and the estimate is within limits, compile once (seed 1, `engineFallback = false`, same base), append only error diagnostics to `preview->diagnostics` and the merged diagnostics, set `preview->ok = false` when any was added
- [X] T003 Update the `checkPlan` contract comment in include/midigenesis/mgl/editor.h (stages: load, generator-free preview, engine stage; errors only)

## Phase 3: User Story 1 - Validate refuses a plan whose engine will refuse it (P1)

**Independent test**: `core.mgl_validate_engine_preconditions`

- [X] T004 [US1] Write tests/mgl/engine_preconditions_check.cpp: P019-style plan (bass REGISTER C2..G2) refused by checkPlan with `mgl.compile.engine_failed` (fails before T002); strict compile gives the same code; `midigenesis mgl validate` exits 6 and `--json` prints ok false (CLI path passed as an argument); MCP `mgl.lint` result not ok with the finding
- [X] T005 [US1] Add engine-stage errors as error findings (rule = code) to MCP `mgl.lint` (runLint) in src/mcp/tools/mgl_tools.cpp, so `ok` is false
- [X] T006 [US1] Register `core.mgl_validate_engine_preconditions` (mg_core_tests program, PASS_REGULAR_EXPRESSION "mgl_validate_engine_preconditions_check: OK") in tests/core/CMakeLists.txt (registered in tests/mgl/CMakeLists.txt beside the other mgl checks)

## Phase 4: User Story 2 - A valid plan stays valid and compiles (P1)

- [X] T007 [US2] Extend tests/mgl/engine_preconditions_check.cpp: C2..C3 plan ok and compiles strictly; every guide example that validated ok still validates ok with the same warnings and compiles strictly

## Phase 5: User Story 3 - Patch overlap found by validation (P2)

- [X] T008 [US3] Extend tests/mgl/engine_preconditions_check.cpp: a THEME C4 at beat 1 plus a PATCH NOTE C4 at the same time is refused with `mgl.patch.overlap` by validation and by the strict compile

## Phase 6: Polish

- [X] T009 Keep `core.mgl_validate_engine_preconditions` in the core step (a core.* test; no core-step-dropped-tests.tsv entry)
- [ ] T010 Build Release and run `core.mgl_validate_engine_preconditions`, the `mgl` tests, `unit.r6_mcp_validate_matches_cli` and the studio plan tests (build token, QUIET check)

## Dependencies

T001 -> T002 -> T004..T008; T005 independent of T004; T006 after T004. US2 and US3 extend the US1 test file.

## Implementation strategy

MVP is US1 (T002, T004..T006); US2 is the guard that must pass before merge; US3 adds coverage.
