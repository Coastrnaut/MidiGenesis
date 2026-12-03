# Tasks: MG-622 Anti-gaming guards

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md
**Tests**: required (constitution V, test-first with a red-phase log).

## Phase 1: Setup

- [X] T001 Register the Qt-free check `core.melody_guards` (program `melody_guards_check`, links mg_mcp, MG_FIXTURE_DIR/MG_DOCS_DIR defined) and the measuring program `melody_guard_sweep` (links mg_core) in tests/CMakeLists.txt
- [X] T002 Add header stubs (declarations only, per contracts/melody-guards-core.md) in include/midigenesis/evolution/melody_guards.h and an empty-bodied src/evolution/melody_guards.cpp returning defaults so the check compiles

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/melody_guards_check.cpp steps: table (5 bands: `interval_entropy_floor` >= 0.5 reject, `range_ceiling` <= 36 reject, `stepwise_ceiling` <= 0.75 alarm, `range_alarm` <= 24 alarm, `note_count_floor` >= 0.5 alarm; 3 objectives; every source non-empty), measure oracle vs `melody.stepwise_ratio`/`melody.interval_entropy` metrics, synthetic trill/alarm/sweep fixtures, song guards, guarded ranking, MCP search/rank/refine guards on/off, lofi gate scenarios (gate code asserted equal to `evaluate.gate`'s first error code, not a literal, because MG-618 owns gate reasons), reduced cookbook sweep, design-note table match
- [X] T004 Build Release and run `ctest -R core.melody_guards`; save the failing output as .autonomy/evidence/MG-622/red-phase.log. Before any product change, record golden FNV-1a digests of pre-feature `evolve.search` (replay view), `evolve.rank` and `evolve.refine` responses on fixed requests (step `legacy_golden`) so `guards:false` equality (SC-004) has an oracle; the digests ignore only the new `guards` block and `gate_passed`/eligibility fields

## Phase 3: User Story 1 - search cannot crown a degenerate melody (P1) MVP

**Independent test**: melody_guards_check steps `search_guards` and `search_guards_off`.

- [X] T005 [US1] Implement defaultGuardBands/defaultGuardObjectives (version `mg.melody_guards.v1`, sources) in src/evolution/melody_guards.cpp
- [X] T006 [US1] Implement measureMelodyLine (known iff >= 8 intervals), regionLine, isMelodicRole (Lead, Winds, Brass), checkRegionGuards, withGuardObjectives in src/evolution/melody_guards.cpp
- [X] T007 [US1] Wire guards into evolve.search (`guards` default true; region per melodic gene; reject `evolve.guard.<measure>`; `guard_alarms`; ranking with guard objectives; `guards` block) in src/mcp/evolution_tools.cpp

## Phase 4: User Story 2 - search winner passes the gate (P1)

**Independent test**: steps `lofi_gate_required` (no candidate, `gate.range` named) and `lofi_gate_fixed` (stored winner passes `evaluate.gate`).

- [X] T008 [US2] Add `require_gate` to evolve.search (reject with the first gate error code; lock reference = opened project for candidate targets) and `gate_passed` on stored entries in src/mcp/evolution_tools.cpp

## Phase 5: User Story 3 - rankings put guard-passing versions first (P2)

**Independent test**: steps `rank_guards` and `sweep_reduced`; tests/unit/test_mcp_evolution.cpp `rankMatchesLibrary` with `guards: false`.

- [X] T009 [US3] Implement checkSongGuards and rankWithGuards (stable partition eligible first; guards off and no gate = library order) in src/evolution/melody_guards.cpp
- [X] T010 [US3] Wire evolve.rank (`guards`, `require_gate`, `eligible`, `guard_findings`, `gate_passed`, renumbered rank) in src/mcp/evolution_tools.cpp
- [X] T011 [P] [US3] Write the measuring tool tests/tools/melody_guard_sweep.cpp (15 cookbook presets, enabled lead engines, seeds 1-3, metrics averaged per engine, objectives motif recurrence more + stepwise more, guards on/off; prints top lead and entropy per genre)
- [X] T012 [US3] Update tests/unit/test_mcp_evolution.cpp: library comparisons pass `guards: false`; add a guarded rank case

## Phase 6: User Story 4 - refinement keeps melody health (P2)

**Independent test**: step `refine_guards`.

- [X] T013 [US4] Implement newHardFindings and wire evolve.refine (guard objectives in score/vector, constraint = no new hard finding + gate when required, `mcp.evolve.gate_failed` on a gate-failing start, `best_guard_findings`, `best_gate_passed`) in src/mcp/evolution_tools.cpp

## Phase 7: User Story 5 - bands explained and sourced (P3)

- [X] T014 [P] [US5] Write docs/round5/research/anti-gaming-guards.md (band table matching the core table, sources, limits: heuristic until calibrated; i22 reproduction status)
- [X] T015 [US5] Add the input/output schema fields and descriptions for the three tools in src/mcp/evolution_tools.cpp

## Phase 8: Polish and verification

- [X] T016 Regenerate docs/mcp/tool-catalog.md and tests/fixtures/mcp/interop/*.expected.jsonl; record old/new SHA-256 in .autonomy/evidence/MG-622/fixture-hashes.md
- [X] T017 Release build + `ctest -R "core\.melody_guards|core\.mcp_standalone|mcp\.|McpEvolution|role_tool|governance|docs"`; core-release build + `ctest --preset windows-msvc-core-release -R "core\.(melody_guards|mcp_standalone)"`; logs in .autonomy/evidence/MG-622/
- [X] T018 Run melody_guard_sweep (full) and save .autonomy/evidence/MG-622/sweep.log; run the lofi measurement and save .autonomy/evidence/MG-622/lofi-i22.log
- [X] T019 Commit scoped on feat/mg-622-anti-gaming-guards (no ledger edits, no attribution)

## Dependencies

T001-T002 → T003-T004 (red) → US1 (T005-T007) → US2 (T008) → US3 (T009-T012) → US4 (T013) → US5 (T014-T015) → T016-T019.
US3/US4 depend on the core table from US1; T011 and T014 can run in parallel with T010/T013.

## Parallel example

T011 (sweep tool) and T014 (design note) touch separate files and can be written while T010 is built.

## Implementation strategy

MVP = US1 + US2 (the search, the gamed tool). Then rank, refine, documentation, regenerated fixtures and evidence.

## Requirement map

| Req | Tasks | Tests |
|---|---|---|
| FR-001 | T005 | step table |
| FR-002 | T006 | step measure_oracle |
| FR-003 | T007 | search_guards |
| FR-004 | T008 | lofi_gate_* |
| FR-005 | T009, T010 | rank_guards, sweep_reduced, McpEvolution |
| FR-006 | T013 | refine_guards |
| FR-007 | T007, T010, T013 | search_guards_off, McpEvolution |
| FR-008 | T015 | all MCP steps read `guards` |
| FR-009 | T014 | design_note step |
| FR-010 | T011, T018 | sweep.log |
