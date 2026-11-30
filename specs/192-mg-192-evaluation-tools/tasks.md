# Tasks: MG-192 Evaluation tools

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/evaluation-tools.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Declare `registerEvaluationTools(ToolRegistry&)` in include/midigenesis/mcp/music_tools.h with a stub in src/mcp/evaluation_tools.cpp registered from `builtinRegistry()` (src/mcp/tool_registry.cpp) (FR-008)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_evaluation.cpp: gate pass on a three-part plan, `required_roles` [piano] and `exact_bars` 3 fail with `gate.missing_role` / `gate.duration`; metric values, raw, confidence and unknown flags equal `analysis::computeSymbolicMetrics` on the stored score (unknown → no `value`), `family`/`ids` filters and paging; `style` fit with `fit_source`; diagnose equals `analysis::localizeMetric`; compare rows equal `analysis::candidateDifferences`, relation equals `objectiveDominates`; uncertainty rows equal `analysis::sensitivitySweep`; invalid score (pitch 130 injected into the session score) refused by metrics, diagnose, compare and uncertainty with `mcp.evaluate.invalid_score` while `evaluate.gate` lists the error; banned-word scan (good, better, best, pleasing, beautiful, excellent, high quality) over all evaluation descriptions and results; `assessment.aesthetic_judgement` false on every measuring result; `low > high` objective and unknown metric refused; render-level metric refused by diagnose; MG-192 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-192/red-phase-build.log (SC-001..SC-004)

## Phase 3: User Story 1 - Validity and honest measurement (P1)

- [X] T003 [US1] Implement the validity check (`validateComposition` errors → `mcp.evaluate.invalid_score`, first three messages) and the fixed `assessment` record in src/mcp/evaluation_tools.cpp (FR-006, FR-007)
- [X] T004 [US1] Implement `evaluate.gate` (`required_roles` 0..13 role names, `exact_bars` 1..100000, `enforce_ranges` default true; candidate lock reference = its project; diagnostics <= 200 with `truncated`) in src/mcp/evaluation_tools.cpp (FR-001)
- [X] T005 [US1] Implement `evaluate.metrics` (`family`?, `ids` 1..64, `style` enum, `offset`, `limit` 1..200 default 50; value omitted when unknown; descriptor fields; `fit`/`fit_source`/band; `summary`) with a once-per-process calibration profile in src/mcp/evaluation_tools.cpp (FR-002)

## Phase 4: User Story 2 - Localized diagnoses (P1)

- [X] T006 [US2] Implement `evaluate.diagnose` (`metric` 1..64, `kinds` ⊆ bar|track|phrase, `threshold` 0.01..1 default 0.15, `max_flagged` 1..50 default 10; note ids <= 64 per slice) in src/mcp/evaluation_tools.cpp (FR-003)

## Phase 5: User Story 3 - Comparison and uncertainty (P2)

- [X] T007 [US3] Implement `evaluate.compare` (`candidate_a`?, `candidate_b`, `ids`?, `objectives` 1..16 {`metric`, `sense` more|less|target, `low`, `high` 0..1, `weight` 0..100}; rows <= 200; relation) in src/mcp/evaluation_tools.cpp (FR-004)
- [X] T008 [US3] Implement `evaluate.uncertainty` (`perturbation` transpose|tempo|velocity|thin, `steps` 1..6 default 3, `ids`?; rows and `confidence` summary) in src/mcp/evaluation_tools.cpp (FR-005)

## Phase 6: Polish

- [X] T009 Regenerate and review tools/list golden lines in tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (evaluation tools added only)
- [X] T010 [P] Document evaluation tools, the validity rule and the assessment record in docs/mcp/protocol.md
- [X] T011 Build Debug/Release, Release CTest `mcp|evaluation`, core-only preset; save .autonomy/evidence/MG-192/feature-check.log (SC-004)

## Dependencies

T001 → T002 (red) → T003 → T004, T005 → T006 → T007, T008 → T009 → T010 → T011.

## Implementation Strategy

MVP = US1 (validity + metric vector without aesthetic claims); US2 localization; US3 comparison and uncertainty.

## Phase 7: Convergence

- [X] T012 Test the calibrated interpretation in tests/unit/test_mcp_evaluation.cpp: style `pop_rock` gives at least one metric with `fit_source` calibrated whose `fit` equals `analysis::interpretCalibrated` and band equals the profile target; an unknown style is refused with `mcp.evaluate.unknown_style` per FR-002 (partial)
- [X] T013 Test that `evaluate.compare` with a `candidate_b` of another project is refused with `mcp.inspect.candidate_mismatch` in tests/unit/test_mcp_evaluation.cpp per Spec Edge Cases (partial)
