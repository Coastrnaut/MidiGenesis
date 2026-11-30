# Tasks: MG-193 Evolution tools

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/evolution-tools.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Declare `registerEvolutionTools(ToolRegistry&)` in include/midigenesis/mcp/music_tools.h with a stub in src/mcp/evolution_tools.cpp registered from `builtinRegistry()` (src/mcp/tool_registry.cpp) (FR-007)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_evolution.cpp with a two-part plan (BASS bass_octave following harmony, LEAD contour_arch; sections A, B of 4 bars): search budget caps (`report.evaluations` ≤ `max_evaluations` and ≤ population × (generations + 1), stop reasons budget|generations), lineage (parents are earlier ids, operations initial|mutation|recombination, initial individuals have no parents), deterministic replay (identical result JSON from two fresh fixtures; `candidate.create` with each stored `transaction` gives the stored `revision`), project unchanged, locked LEAD → every evaluation rejected with `mgl.tx.locked_track` and `mcp.evolve.no_candidate`, stale revision, unknown strategy; `evolve.rank` equals `analysis::rankCandidates`; `evolve.mutate`, `evolve.recombine`, `evolve.refine` reports equal library calls on copies with the same seed, locked notes untouched, project revision unchanged, `refine` proposals ≤ iterations; schema caps (population 17, max_evaluations 65, iterations 101, strategies 9); `evolve.operators` lists the catalog; MG-193 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-193/red-phase-build.log (SC-001..SC-004)

## Phase 3: User Story 1 - Bounded, replayable search (P1)

- [X] T003 [US1] Implement shared objective parsing (1..8 {`metric`, `sense` more|less|target, `low`, `high` 0..1, `weight` 0..100}; `mcp.evaluate.bad_objective`, `mcp.evaluate.unknown_metric`) and genome → transaction building in src/mcp/evolution_tools.cpp (FR-001, FR-003)
- [X] T004 [US1] Implement `evolve.search` (genes 1..4 {`track`, `section` | `from_bar`+`to_bar`, `strategies` 1..8}, `population` 2..16 (8), `generations` 1..8 (3), `max_evaluations` 1..64 (24), `keep` 1..4 (1), `seed`; evaluation on copies via `mgl::applyTransaction`; MG-274 ranking; tournament, recombination, mutation; lineage; diversity; storage via `createCandidate`; replay record) in src/mcp/evolution_tools.cpp (FR-001..FR-004)

## Phase 4: User Story 2 - Ranking (P1)

- [X] T005 [US2] Implement `evolve.rank` (`include_project`, `candidates` 0..16, `objectives`, `unknown_policy`) in src/mcp/evolution_tools.cpp (FR-005)

## Phase 5: User Story 3 - Previews (P2)

- [X] T006 [US3] Implement `evolve.operators`, `evolve.mutate` (`op` catalog enum, `track` −1..255, `start_bar` 1..100000, `bars` 0..1000, `seed`; id lists ≤ 256) and `evolve.recombine` (`candidate_a`?, `candidate_b`?, `kind` enum, `track`, `seed`) in src/mcp/evolution_tools.cpp (FR-006)
- [X] T007 [US3] Implement `evolve.refine` (`method` hill_climb|beam|annealing|pareto, `objectives`, `ops` ≤ 16, region, `iterations` 1..100 (20), `seed`) in src/mcp/evolution_tools.cpp (FR-006)

## Phase 6: Polish

- [X] T008 Regenerate and review tools/list golden lines in tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (evolution tools added only)
- [X] T009 [P] Document evolution tools, caps, lineage and replay in docs/mcp/protocol.md
- [X] T010 Build Debug/Release, Release CTest `mcp|evolution`, core-only preset; save .autonomy/evidence/MG-193/feature-check.log (SC-004)

## Dependencies

T001 → T002 (red) → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010.

## Implementation Strategy

MVP = US1 (bounded replayable search); US2 ranking; US3 previews.

## Phase 7: Convergence

- [X] T011 Report `locked_notes_unchanged` from `evolve.refine` (every locked note of the start state present unchanged in the best state) in src/mcp/evolution_tools.cpp and test it with a locked LEAD note in tests/unit/test_mcp_evolution.cpp per US3/AC1 (partial)
- [X] T012 Test that `evolve.search` with `keep` 2 and one free candidate slot is refused and stores nothing in tests/unit/test_mcp_evolution.cpp per Spec Edge Cases (partial)
