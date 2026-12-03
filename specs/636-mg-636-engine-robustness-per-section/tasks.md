# Tasks: MG-636 Engine robustness per section

**Input**: Design documents from `specs/636-mg-636-engine-robustness-per-section/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/engine-fallback.md, quickstart.md

Tests are required (constitution V, test-first). Requirement mapping in brackets.

## Phase 1: Setup

- [X] T001 Create evidence folder `.autonomy/evidence/MG-636/` and record the source revision (`git rev-parse HEAD`) in `.autonomy/evidence/MG-636/revision.txt`
- [X] T002 Add the header `include/midigenesis/generators/engine_limits.h` with the contract API (EngineLimits fields `minBars` "int 1..8, 0 = none", `minSpan` "int 0..fixture span, -1 = none", `fixtureSpan`, `barsReason`, `spanReason`; EngineFallback; SectionRun; fallbackChain; runWithFallback; describeFallback) and a stub `src/generators/engine_limits.cpp` registered in `src/CMakeLists.txt` (mg_core); re-run `cmake --preset windows-msvc` and `windows-msvc-core`

## Phase 2: Foundational (tests first)

- [X] T003 Write the Qt-free check `tests/core_standalone/engine_robustness_check.cpp` (prints `engine_robustness_check: OK`): limits for `af_rondo` have minBars > 1 and the engine fails at minBars-1 and succeeds at minBars [FR-008, US2-3]; every fallbackChain engine is registered and measures minBars == 1 [FR-011]; runWithFallback on a succeeding engine equals `reg.run` byte for byte with no fallback [FR-005]; on a failing engine it returns fallback notes with `used` set, deterministically twice [FR-001, FR-007]; a custom registry without chain engines yields `used` empty and no notes [FR-003]; MGL compile of a 2-bar-intro plan for each `af_*` engine succeeds; when the engine fails at 2 bars (per its measured minBars) there is exactly one `mgl.compile.engine_fallback` warning per failing cell naming section, track, engine, fallback and code [FR-002, SC-001, SC-004]; the same plan with `engineFallback=false` fails with `mgl.compile.engine_failed` [FR-006]; source map origin of the fallback cell is the fallback engine and the track engine stays requested [FR-012]; composeSong with a failing override succeeds and reports a fallback [FR-004]
- [X] T004 Register `core.engine_robustness` in `tests/CMakeLists.txt` (mg_core_tests runner, every preset)
- [X] T005 Build Release, run `ctest -R core.engine_robustness` and save the failing (red) log to `.autonomy/evidence/MG-636/red-phase.log`

## Phase 3: User Story 1 - A full song survives one short section (P1) MVP

**Goal**: a failing engine in one section never aborts the song; every fallback is announced.
**Independent test**: T003 MGL and composeSong cases.

- [X] T006 [US1] Implement `fallbackChain`, `runWithFallback` (requested engine first; on failure each chain engine except the requested one, with only the params the fallback declares; same stream) and `describeFallback` in `src/generators/engine_limits.cpp`
- [X] T007 [US1] Append `bool engineFallback = true;` to `CompileOptions` in `include/midigenesis/mgl/compiler.h`
- [X] T008 [US1] Replace only the engine fail block in step 4 of `src/mgl/compiler.cpp` with runWithFallback when `options.engineFallback`, emitting warning `mgl.compile.engine_fallback` at the track path with the measured-minimum hint, origin = used engine; keep the old error when disabled
- [X] T009 [US1] Append `fallbacks` to `ComposeReport` in `include/midigenesis/generators/song.h` and use runWithFallback in `src/generators/song.cpp`, adding one report note per fallback
- [X] T010 [US1] Print `fallback: ...` lines in `cmdGenerate` of `src/cli/main.cpp` (only when present)
- [X] T011 [US1] Update `TestMglCompiler::engineFailureAndClipping` in `tests/unit/test_mgl_compiler.cpp`: strict option keeps `mgl.compile.engine_failed`; default compiles with a fallback warning (custom registry: silent cell)
- [X] T012 [US1] Add MGL fixture `tests/fixtures/mgl/robustness/short_intro.mgl` (original plan: 2-bar INTRO with `af_rondo`, 8-bar VERSE) used by the check and quickstart

## Phase 4: User Story 2 - The catalogue lists each engine's limits (P1)

**Goal**: measured min bars and min register span per engine, documented and fresh.
**Independent test**: `catalog.engine_limits` freshness + `cli.catalog_describe_limits`.

- [X] T013 [US2] Implement `measureEngineLimits` / `measureCatalogLimits` in `src/generators/engine_limits.cpp` per research R4 (bars 1..8 at start bar 0; centred spans 0..fixture span at 8 bars; reasons = error code below each limit)
- [X] T014 [US2] Add `limits-report` / `limits-check` to `tests/tools/catalog_tool.cpp` writing/comparing `docs/catalog/engine-limits.md` (method, chains, one row per engine, and how the page differs from the per-plan lint probe `lint.register.engine_minimum`; analyze finding D1); register `catalog.engine_limits` in `tests/CMakeLists.txt` (TIMEOUT 600, regex `engine_limits: [0-9]+ engines, report fresh`)
- [X] T015 [US2] Print `min_section_bars=` and `min_register_span=` in `cmdCatalog` of `src/cli/main.cpp`; add `cli.catalog_describe_limits` test in `tests/CMakeLists.txt`
- [X] T016 [US2] Generate `docs/catalog/engine-limits.md` from the built tool; link it from `docs/catalog/README.md` and update any mg-verify block that shows `catalog ID` output

## Phase 5: User Story 3 - Strict compiles stay available (P2)

- [X] T017 [US3] Covered by T007/T008/T011 (strict option); confirm bench/real-validation callers that measure raw plan validity keep their documented behaviour (grep `mgl::compile(` in `src/` benchmarks and record the decision in research.md; analyze finding U1)

## Phase 6: Polish and verification

- [X] T018 Build Release and core-release with `-j 16`; run targeted (`core.engine_robustness|catalog.engine_limits|cli.catalog_describe`) and regressions (`mgl|generators|catalog|corpus|lint|mcp|docs`) in Release and core; save logs (with test durations, NFR-002) in `.autonomy/evidence/MG-636/`
- [X] T019 Regenerate any generated doc or fixture that changed (catalog docs, MCP interop fixtures, model reference) from tool output; confirm `docs/catalog/fixtures.json` is unchanged
- [X] T020 Record the acceptance demonstration (`.autonomy/evidence/MG-636/acceptance-demo.log`), limits summary and limitations in the commit message and the agent report; commit scoped changes

## Optional real validation (not required, not run)

- An AI-authored full song through in-app Claude/Qwen hitting a fallback: needs a provider run and an owner budget; out of scope (offline feature).

## Dependencies

T001-T002 → T003-T005 (red) → US1 (T006-T012) and US2 (T013-T016) in parallel (different functions; T014/T015 depend on T013) → US3 → Polish.

## Parallel examples

- T011 and T012 [different files] after T008; T015 and T014 after T013.

## Implementation strategy

MVP = US1 (no song lost to one short section). US2 adds prevention via documented limits. US3 is a guard on existing contracts.

## Phase 7: Convergence

- [X] T021 Test that runWithFallback skips the requested engine when it is in its own role chain (`contour_arch` at a 1-semitone register falls back to `chord_tone_weighted`) in tests/core_standalone/engine_robustness_check.cpp per Spec Edge Cases (partial)
- [X] T022 Assert exactly one `mgl.compile.engine_fallback` warning per failing cell (an `af_*` engine failing only in the 2-bar INTRO) in tests/core_standalone/engine_robustness_check.cpp per SC-001 (partial)
