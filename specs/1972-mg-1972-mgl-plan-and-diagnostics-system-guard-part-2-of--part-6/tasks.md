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

- [x] T001 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5410 Passed) [P] Create fixtures tests/fixtures/mgl/mg1972/narrow_lead.mgl (a lead track whose engine's measured minimum span is above its REGISTER span; engine chosen from tests/resources/generated/reference/catalog/engine-limits.md), none_fits.mgl (a 1-semitone REGISTER that every lead engine refuses) and fits.mgl (wide REGISTER)
  Wording note (asked for in C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2, read at 61ca852466; box left open for a re-read): none_fits.mgl is not refused by every lead engine: among the built-in engines one always fits a narrow lead. The test therefore checks it with a list of engines that holds phrase_sentence only, which refuses it (tests/mgl/register_warning_check.cpp:118-127). So "a 1-semitone REGISTER that every lead engine refuses" reads "a 1-semitone REGISTER that phrase_sentence, the only engine in the test's list, refuses".
- [x] T002 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5410 and 4651 Passed) Create tests/mgl/register_warning_check.cpp with cases warn, none_fits, clean, lint_agrees, compile_honest, timing (prints "register_warning_check <case>: OK"); register `mgl.register_warning` running all cases in tests/mgl/CMakeLists.txt with TIMEOUT 300; add the honesty entry in tests/r6/end_user_paths/honesty-reasons.json and, if the core filter drops it, a row in tests/governance/gate_core_step/core-step-dropped-tests.tsv
  Note in place of "add the honesty entry ..." (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; box left open for a re-read): No honesty entry is needed: governance.r6_test_honesty passes without one.
  Wording note (asked for in C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2, read at 61ca852466, which finds the note above true; box left open for a re-read): "add the honesty entry in tests/r6/end_user_paths/honesty-reasons.json" reads "add an honesty entry only if governance.r6_test_honesty asks for one"; it asks for none.

## Phase 2: Foundational

- [x] T003 (gate 38, run 20261231T112840Z at 61ca852466: mgl.register_warning Passed; independent reader: yes, src/mgl/lint.cpp:698-730, caseFirstFit; the cache key isn't asserted; read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Add `RegisterFit registerFit(const std::string& engine, TrackRole role, int low, int high, const gen::GeneratorRegistry& reg, ProbeCache& cache)` to include/midigenesis/mgl/lint.h and src/mgl/lint.cpp: probes the engine with `probeEngine`; when infeasible, walks `gen::fallbackChain(role)` then `reg.list(true)` ids of that role in catalogue order, skipping the requested engine and duplicates, and sets `fit` to the first whose probe is feasible ("fit is set only when feasible == false and a candidate's probe is feasible; candidates exclude `engine`"); the cache key is (engine, role, low, high)

## Phase 3: User Story 1 - Warned at validation (P1) MVP

**Independent test**: `mgl.register_warning` cases warn, none_fits, clean, compile_honest, timing

- [x] T004 (gate 38, run 20261231T112840Z at 61ca852466: mgl.register_warning Passed; independent reader: yes for the main case, as built in `checkRegisterFit`, src/mgl/arrangement.cpp:359-383, not in `checkArrangement`; no test covers section-override engines or the drum and unknown-engine skips; read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) [US1] In src/mgl/arrangement.cpp `checkArrangement`: for each pitched track with REGISTER and each engine of the track (track ENGINE and section-override engines, plan order; drum roles, unknown engines and tracks without REGISTER skipped), call `registerFit` and add warning `mgl.sem.register_engine_fit` at `/tracks/<i>/register` with the message of contracts/register-warning.md
- [x] T005 (gate 38, run 20261231T112840Z at 61ca852466: governance.interface_index, core.diagnostic.stable_id_and_name and cli.r6_mgl_diagnostics_explain Passed; independent reader: yes, src/mgl/diagnostic_registry.cpp:292, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) [P] [US1] Register `{"mgl.sem.register_engine_fit", 'w', 'a', ...}` with name "register cannot host engine" in src/mgl/diagnostic_registry.cpp and any interface index row the registry test requires (tests/governance/interface_index/interface_index.cmake)
- [x] T006 (gate 38, run 20261231T112840Z at 61ca852466: mgl.register_warning Passed; independent reader: yes, register_warning_check.cpp:72-78, :132, :136-140; the none_fits sentence is checked on a list with one engine; read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) [US1] Cases warn/none_fits/clean in tests/mgl/register_warning_check.cpp: one warning naming needed span, example range and a fit whose own `probeEngine` is feasible; none_fits says "no built-in engine of role lead works in"; fits.mgl diagnostics equal those without the feature (no new code)
- [x] T007 (gate 38, run 20261231T112840Z at 61ca852466: mgl.register_warning Passed; independent reader: yes, register_warning_check.cpp:165-184; the general code `mgl.compile.engine_failed` is also accepted as the engine's own, slightly weaker than this text; read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) [US1] Case compile_honest: compile narrow_lead.mgl with default `CompileOptions` (engineFallback on) and with it off; pass only when an `mgl.compile.engine_fallback` diagnostic names the track, or the compile fails with the engine's own code; fail when the requested engine's notes appear with no such diagnostic
- [x] T008 (gate 38, run 20261231T112840Z at 61ca852466: mgl.register_warning Passed; independent reader: yes, register_warning_check.cpp:205-210, measured against fits.mgl, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) [US1] Case timing: validating an 8-track copy of narrow_lead.mgl adds under 1 s against the same plan with the check disabled through a test-only option (or measured against fits.mgl of equal size)

## Phase 4: User Story 2 - Lint and validation agree (P2)

**Independent test**: `mgl.register_warning` case lint_agrees

- [x] T009 (gate 38, run 20261231T112840Z at 61ca852466: mgl.register_warning, core.mgl_lint and core.mgl_lint_engine_preconditions Passed; independent reader: yes, src/mgl/lint.cpp:329-335, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) [US2] In src/mgl/lint.cpp `checkEngineRegisters`, replace the hint suffix "or choose an engine that works in a narrower band" with the fit sentence from `registerFit`; code `lint.register.engine_minimum` and Error severity unchanged
- [x] T010 (gate 38, run 20261231T112840Z at 61ca852466: mgl.register_warning, core.mgl_lint, core.mgl_lint_purity, core.mgl_lint_engine_preconditions and the seven cli.mgl_lint_* tests Passed; independent reader: yes, caseLintAgrees, register_warning_check.cpp:154-156, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) [US2] Case lint_agrees: `lintPlan` on narrow_lead.mgl names the same fit engine as the validation warning; update expected hint text in existing lint tests (core.mgl_lint, cli lint tests) if they pin the old suffix

## Phase 5: Polish

- [x] T011 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46: no golden gained the warning; the changed message list is named in fd064fc2e2) Regenerate any validate or lint golden under tests/resources that gains the warning (cmake/goldens_update.cmake) and list each changed file in the commit message
- [x] T012 (gate 38, run 20261231T112840Z at 61ca852466: core.r6_mgl_version_corpus Passed; independent reader: yes, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Run core.r6_mgl_version_corpus: outcomes and song hashes unchanged
- [x] T013 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5410 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Run planted faults F1-F3 and record them in research.md; revert
- [x] T014 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z: no. 5410 and all other tests Passed) Run the feature regex and touched-area tests through the test token

## Dependencies

T001-T003 first; US1 (T004-T008) before US2 (T009-T010) since both use `registerFit`; T005 parallel with T004; Phase 5 last.

## Implementation strategy

US1 is the MVP (the acceptance criterion); US2 aligns the opt-in lint.

## Phase 6: Convergence

- [x] T015 (gate 38, run 20261231T112840Z at 61ca852466: mgl.register_warning Passed; independent reader: yes, register_warning_check.cpp:83-115, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Add a case to tests/mgl/register_warning_check.cpp that the named engine is the first fitting one in gen::fallbackChain(role) then catalogue order, and that two runs name the same engine, per FR-003 (partial)
