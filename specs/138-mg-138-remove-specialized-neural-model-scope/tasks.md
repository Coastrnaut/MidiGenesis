# Tasks: MG-138 Remove specialized neural model scope

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/scope-check-cli.md, quickstart.md
**Tests**: required (constitution §V): new tests are written and seen failing before the removal.

## Phase 1: Setup

- [x] T001 Create `.autonomy/evidence/MG-138/` for red-phase logs

## Phase 2: Foundational tests (red first)

- [x] T002 [P] Write `tests/scripts/test_scope_check.py` (stdlib unittest): clean temp tree passes; a temp copy with "Text2midi" in `src/x.cpp`, "NeuralAdapter" in a header, a `tokenize(` call, and "magenta" in `models/manifests/x.json` each fail naming file and term; excluded paths (`specs/`, `docs/archive/`, `.autonomy/`) and allowlisted `scripts/ledger.py` never fail; register as `governance.active_scope_negative` in `tests/CMakeLists.txt`
- [x] T003 [P] Add `legacyNeuralRoutesToFallback` to `tests/unit/test_ai.cpp`: a `neural:*` bass with fallback composes, bass uses the fallback and `RouteDecision.reason == "legacy neural engine removed (round 2)"`; a `neural:*` choice with no fallback returns `router.no_fallback` naming the role; remove the `tokenizerRoundTrip` test
- [x] T004 [P] Update `tests/qt/test_worker_host.cpp`: drop neural-adapter protocol tests; keep and extend generic WorkerHost + `checkManifest` tests (shipped manifest has exactly the local LLM entry, blocked; a user manifest listing a removed model kind is ignored/never approved)
- [x] T005 [P] Update `tests/gui/test_studio.cpp` `modelManagerNoNetworkAndGating`: model manager lists manifest entries only (no adapter connect buttons, no "text2midi" etc. object names), still zero network objects
- [x] T006 Register `governance.active_scope` (`scripts/scope_check.py`) in `tests/CMakeLists.txt`; build and record the failing build/tests to `.autonomy/evidence/MG-138/red-phase-build.log`

## Phase 3: User Story 1 - No specialized neural models (P1) MVP

- [x] T007 [US1] Implement `scripts/scope_check.py` per contract (include/exclude paths, FR-010 terms, justified allowlist: `scripts/ledger.py`, `CLAUDE.md`, `docs/research/round2-musical-intelligence.md`)
- [x] T008 [US1] Move the five entries verbatim from `models/manifests/candidates.json` to `docs/archive/round1-neural-candidates.json` (schema "midigenesis.archived-model-candidates", note "historical; never loaded", removed_by "MG-138"); active manifest keeps only the local LLM entry
- [x] T009 [US1] Remove `AdapterSpec`, `neuralAdapters()`, `NeuralAdapter` from `include/midigenesis/qt/worker.h` and `src/qt/worker.cpp` (keep WorkerHost, checkManifest)
- [x] T010 [US1] Rework the Model Manager in `src/gui/panels.{h,cpp}` to list manifest entries (name, kind, approval) read-only with accessible names; remove adapter connect buttons
- [x] T011 [US1] Remove `TokenizerConfig`, `TokenizeReport`, `tokenize`, `detokenize`, `vocabularyJson` from `include/midigenesis/ai/ai.h` and `src/ai/ai.cpp`

## Phase 4: User Story 2 - Old projects keep working (P1)

- [x] T012 [US2] In `src/ai/ai.cpp` route `EngineKind::Neural` (or `neural:` engines) to fallback with reason "legacy neural engine removed (round 2)"; keep typed `router.no_fallback`; keep `reproducibilityManifest` labelling `neural:` tracks nondeterministic (existing behaviour) and add a test asserting it in `tests/unit/test_export.cpp`

## Phase 5: User Story 3 - History stays honest (P2)

- [x] T013 [US3] Move `docs/research/model-candidates.md` to `docs/archive/model-candidates-round1.md` with a historical header; update `docs/guides/engines.md`, `docs/licenses/dependencies.json`, `docs/licenses/review-register.md` (row 10) to state the round-2 removal and link the archive
- [x] T014 [US3] Run `python -I scripts/baseline_check.py check` (136/136 unchanged) and `python -I scripts/scope_check.py` (clean)

## Phase 6: Polish

- [x] T015 Full Debug/Release/core CTest green; commit; gate `scripts/run-gates.ps1 -Feature MG-138` (configure, build/test debug+release, core); record ledger; push
  - Ticked in MG-146 audit (2026-11-30): evidenced by commit 4d5a32b (native gate evidence; ledger pass) and the MG-138 gate manifest recorded in the ledger.

## Dependencies

T001 → T002..T005 (parallel, different files) → T006 (red) → T007..T011 → T012 → T013 → T014 → T015.

## Implementation Strategy

MVP = US1 (removal + scope check). US2 legacy routing is required for acceptance; US3 docs complete it.

## Phase 7: Convergence

- [x] T016 Add a save/load round-trip test for a project whose track engine is a legacy neural engine (opens unchanged, engine string preserved) in tests/unit/test_project.cpp per US2/AC2 (partial)
