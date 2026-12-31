# Tasks: register warning before compile (MG-1972)

**Input**: specs/1972-mg-1972-mgl-plan-and-diagnostics-system-guard-part-2-of--part-6/ (plan.md, spec.md, research.md, data-model.md, contracts/register-warning.md)

**Tests**: requested by the ledger acceptance.

**Feature CTest regex**: `^(mgl\.register_warning|core\.mgl_lint(_engine_preconditions)?|cli\.mgl_lint.*|core\.r6_mgl_version_corpus)$`;
touched areas (src/mgl changed): the MGL, CLI and MCP suites per cycle-time rule 2, and `ctest --preset agent-ninja-product`
because tests/ and CMake change.

**Planted faults** (run once each, record the failing case in research.md, revert):
- F1: `checkArrangement` skips the new check → case `warn` of `mgl.register_warning` fails.
- F2: the fit helper returns the first candidate without probing it → case `warn` fails (the named engine refuses the register).
- F3: compile runs the refusing engine and clamps its notes into the register with no diagnostic → case `compile_honest` fails.

## Phase 1: Setup

- [ ] T001 [P] Create fixtures tests/fixtures/mgl/mg1972/narrow_lead.mgl (a lead track whose engine's measured minimum span is above its REGISTER span; engine chosen from tests/resources/generated/reference/catalog/engine-limits.md), none_fits.mgl (a 1-semitone REGISTER that every lead engine refuses) and fits.mgl (wide REGISTER)
- [ ] T002 Create tests/mgl/register_warning_check.cpp with cases warn, none_fits, clean, lint_agrees, compile_honest, timing (prints "register_warning_check <case>: OK"); register `mgl.register_warning` running all cases in tests/mgl/CMakeLists.txt with TIMEOUT 300; add the honesty entry in tests/r6/end_user_paths/honesty-reasons.json and, if the core filter drops it, a row in tests/governance/gate_core_step/core-step-dropped-tests.tsv
  Note in place of "add the honesty entry ..." (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; box left open for a re-read): No honesty entry is needed: governance.r6_test_honesty passes without one.

## Phase 2: Foundational

- [ ] T003 Add `RegisterFit registerFit(const std::string& engine, TrackRole role, int low, int high, const gen::GeneratorRegistry& reg, ProbeCache& cache)` to include/midigenesis/mgl/lint.h and src/mgl/lint.cpp: probes the engine with `probeEngine`; when infeasible, walks `gen::fallbackChain(role)` then `reg.list(true)` ids of that role in catalogue order, skipping the requested engine and duplicates, and sets `fit` to the first whose probe is feasible ("fit is set only when feasible == false and a candidate's probe is feasible; candidates exclude `engine`"); the cache key is (engine, role, low, high)

## Phase 3: User Story 1 - Warned at validation (P1) MVP

**Independent test**: `mgl.register_warning` cases warn, none_fits, clean, compile_honest, timing

- [ ] T004 [US1] In src/mgl/arrangement.cpp `checkArrangement`: for each pitched track with REGISTER and each engine of the track (track ENGINE and section-override engines, plan order; drum roles, unknown engines and tracks without REGISTER skipped), call `registerFit` and add warning `mgl.sem.register_engine_fit` at `/tracks/<i>/register` with the message of contracts/register-warning.md
- [ ] T005 [P] [US1] Register `{"mgl.sem.register_engine_fit", 'w', 'a', ...}` with name "register cannot host engine" in src/mgl/diagnostic_registry.cpp and any interface index row the registry test requires (tests/governance/interface_index/interface_index.cmake)
- [ ] T006 [US1] Cases warn/none_fits/clean in tests/mgl/register_warning_check.cpp: one warning naming needed span, example range and a fit whose own `probeEngine` is feasible; none_fits says "no built-in engine of role lead works in"; fits.mgl diagnostics equal those without the feature (no new code)
- [ ] T007 [US1] Case compile_honest: compile narrow_lead.mgl with default `CompileOptions` (engineFallback on) and with it off; pass only when an `mgl.compile.engine_fallback` diagnostic names the track, or the compile fails with the engine's own code; fail when the requested engine's notes appear with no such diagnostic
- [ ] T008 [US1] Case timing: validating an 8-track copy of narrow_lead.mgl adds under 1 s against the same plan with the check disabled through a test-only option (or measured against fits.mgl of equal size)

## Phase 4: User Story 2 - Lint and validation agree (P2)

**Independent test**: `mgl.register_warning` case lint_agrees

- [ ] T009 [US2] In src/mgl/lint.cpp `checkEngineRegisters`, replace the hint suffix "or choose an engine that works in a narrower band" with the fit sentence from `registerFit`; code `lint.register.engine_minimum` and Error severity unchanged
- [ ] T010 [US2] Case lint_agrees: `lintPlan` on narrow_lead.mgl names the same fit engine as the validation warning; update expected hint text in existing lint tests (core.mgl_lint, cli lint tests) if they pin the old suffix

## Phase 5: Polish

- [ ] T011 Regenerate any validate or lint golden under tests/resources that gains the warning (cmake/goldens_update.cmake) and list each changed file in the commit message
- [ ] T012 Run core.r6_mgl_version_corpus: outcomes and song hashes unchanged
- [ ] T013 Run planted faults F1-F3 and record them in research.md; revert
- [ ] T014 Run the feature regex and touched-area tests through the test token

## Dependencies

T001-T003 first; US1 (T004-T008) before US2 (T009-T010) since both use `registerFit`; T005 parallel with T004; Phase 5 last.

## Implementation strategy

US1 is the MVP (the acceptance criterion); US2 aligns the opt-in lint.

## Phase 6: Convergence

- [ ] T015 Add a case to tests/mgl/register_warning_check.cpp that the named engine is the first fitting one in gen::fallbackChain(role) then catalogue order, and that two runs name the same engine, per FR-003 (partial)
