# Tasks: MG-240 Graph-based composition

**Input**: `specs/240-mg-240-graph-based-composition/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-240`) and create `specs/240-mg-240-graph-based-composition/`

## Phase 2: Foundational (tests first)

- [X] T002 Write graph oracles in `tests/unit/test_graph_composition.cpp`: hand-made weighted graph (path 0-2-1-3, weight 4), exhaustive simple-path enumeration and ceil(d / 2) for scale-step graphs n = 7, 8, 9, K5 and a multigraph with parallel edges and loops (edge multiset), Prim order vs an independent Kruskal weight on 20 weighted K7 graphs, eight distinct variants per shape (FR-001, SC-001)
- [X] T003 Add failure fixtures in `tests/unit/test_graph_composition.cpp`: two triangles (`graph.disconnected` for path, circuit, spanning tree), Königsberg multigraph and a directed graph (`graph.not_eulerian`), no edge at start (`graph.disconnected`), out-of-range vertex (`graph.bad_vertex`); every triad reaches I within two chords (FR-001)
- [X] T004 Add contexts, generic checks (span, register, diatonic, grid, velocity, distinct pitch, <= 3 notes per onset) (FR-007), five properties per spec US2, 5 x 5 seeds x 5 contexts with >= 2 distinct outputs, matrix vs the other four and `random_walk_melody`, `markov_order1`, `motif_sequence_up`, `motif_repetition`, `hp_circle_of_fifths`, `hp_descending_thirds` (FR-002..FR-006, FR-009, SC-002) in `tests/unit/test_graph_composition.cpp`
- [X] T005 Add registry contracts (category `graph`, roles), typed strategy errors (1 bar, span 11, > 8192 steps, pentatonic for the chord graph, unknown id) (FR-008), locked chords read only, baseline (FR-010) in `tests/unit/test_graph_composition.cpp`
- [X] T006 Build and record the failing build in `.autonomy/evidence/MG-240/red-phase-build.log` (exit code included)
- [X] T007 Declare the graph types, operations, fixtures and strategy entry points in `include/midigenesis/generators/graph_composition.h` per contracts/graph-composition-api.md

## Phase 3: User Story 1 - Graph operations (P1)

- [X] T008 [US1] Implement `bfsDistances`, `shortestPath`, `eulerianCircuit`, `primOrder`, `scaleStepGraph`, `functionalChordGraph`, `formShapes`, `motifVariants` in `src/generators/graph_composition.cpp` (FR-001)

## Phase 4: User Story 2 - Strategies (P1)

- [X] T009 [US2] Implement grid/validation and `gc_degree_walk`, `gc_chord_graph`, `gc_path_motif` in `src/generators/graph_composition.cpp` (FR-002..FR-004, FR-007, FR-008)
- [X] T010 [US2] Implement `gc_eulerian_phrase`, `gc_spanning_tree_form` in `src/generators/graph_composition.cpp` (FR-005, FR-006)

## Phase 5: User Story 3 - Failures, provenance, history (P1)

- [X] T011 [US3] Append `gc::registerGraphCompositionStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `242 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-010)
- [X] T012 [US3] Add S101-S105 to `docs/research/sources.json`, `docs/research/source-register.md` and `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-010)
- [X] T013 [US3] Verify the `docs/catalog/fixtures.json` diff only adds `gc_*` entries and the count (SC-003)

## Phase 6: Polish and evidence

- [X] T014 Commit `feat(mg-240): ...` (no attribution lines)
- [X] T015 Debug/Release/core gates on the clean committed tree with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-240/`

## Dependencies

Serial T001 -> T015; T002-T006 before T007-T010; T011 after all strategies; T015 after T014.

## Parallel opportunities

T012 (research docs) is independent of T008-T010.

## Implementation strategy

MVP = graph library with oracles and failures (US1), then strategies (US2), then integration, register and gates (US3).

## Phase 7: Convergence

- [X] T016 Assert in `tests/unit/test_graph_composition.cpp` that an edge with weight 0 makes shortestPath, eulerianCircuit and primOrder fail with `graph.bad_vertex` per FR-001 (partial)
- [X] T017 Assert in `tests/unit/test_graph_composition.cpp` that `gc_path_motif` and `gc_spanning_tree_form` fail with `graph.infeasible` in a 1/4 metre (two half beats per bar) per spec US3.1 (partial)
