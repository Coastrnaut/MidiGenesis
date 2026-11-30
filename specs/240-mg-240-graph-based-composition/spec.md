# Feature Specification: MG-240 Graph-based composition

**Feature Branch**: `worktree-agent-a85ce6799e3cec1e9` (spec directory `240-mg-240-graph-based-composition`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-240 Graph-based composition: Implement scale-degree graph walk, chord-transition graph, shortest-path motif connection, Eulerian phrase traversal and spanning-tree thematic form. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five strategies with graph oracle and disconnected failure. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker found (no network, no data; graph algorithms are textbook mathematics).

- Q: How is the "disconnected failure" demonstrated when every strategy's own graph is connected by construction? → A: At the graph-operation level (FR-001): shortest path between components, Eulerian circuit with edges in two components or no edge at the start, and spanning tree of a disconnected graph each fail with `graph.disconnected`; the strategies also return `graph.disconnected` defensively if a walk ever has no admissible successor (unreachable with the fixed graphs).
- Q: Which oracles count as the "graph oracle"? → A: Exhaustive simple-path enumeration (shortest path), the closed form ceil(d / 2) for scale-step hop counts, an edge-multiset comparison (Eulerian circuit), an independent Kruskal minimum spanning tree weight (Prim order), and the Königsberg multigraph (all degrees odd) as the not-Eulerian fixture.
- Q: What are the exact chord-transition arcs and the triad voicing? → A: Arcs I -> {I, ii, iii, IV, V, vi, vii}, ii -> {V, vii}, iii -> {vi, IV}, IV -> {V, ii, I, vii}, V -> {I, vi}, vi -> {ii, IV, V}, vii -> {I, iii}. Bar b > 0 chooses uniformly among successors whose distance to I is at most the remaining bars. Voicing: the first three register scale pitches from index j0 = min(P / 3, P - 7) whose degree is d, d + 2 or d + 4 (P = scale pitches in the register).
- Q: Which motifs, targets and variants are used? → A: Path motif shapes {0,1,2}, {0,2,1}, {0,-1,1}, {0,2,3}, {0,1,-1} (seeded); transpositions keep the motif in the register and the next statement within N - 2 hops; connectors are Dijkstra paths with the smaller-predecessor tie-break. Spanning-tree shapes {0,1,2,1}, {0,2,1,2}, {0,1,0,2}, {0,2,1,0} (seeded) with variants base, +1, -1, inversion, retrograde, retrograde inversion, inversion +1, retrograde -1; edge weight = L1 distance; Prim from the base with ties to the smaller vertex; anchor = P / 2 clamped so every variant fits.
- Q: How does the seed vary the Eulerian phrase and walk? → A: The walk picks uniformly among non-returning neighbours; the Eulerian phrase picks the lowest of the five positions (0..P - 5) and shuffles the K5 edge order, which changes the circuit Hierholzer's procedure produces.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Trustworthy graph operations with explicit failures (Priority: P1)

A composer (and the tools built on the strategies) relies on graph operations - distances, shortest paths, Eulerian
circuits, spanning-tree growth - being correct, and on impossible requests failing with an explicit reason rather than
producing silent nonsense.

**Why this priority**: The acceptance names a graph oracle and a disconnected failure; every strategy depends on these operations.

**Independent Test**: The operations are checked on hand-made graphs against independent oracles, without music.

**Acceptance Scenarios**:

1. **Given** a hand-made weighted graph and the scale-step graphs, **When** shortest paths are requested, **Then** their total weight equals the minimum over all simple paths (exhaustive enumeration) and hop counts equal the closed form.
2. **Given** a complete graph on five vertices and a multigraph with parallel edges and self-loops, **When** an Eulerian circuit is requested, **Then** it is closed and uses every edge exactly once.
3. **Given** weighted complete graphs, **When** the spanning-tree growth order is requested, **Then** the tree it implies has the weight of a minimum spanning tree computed independently.
4. **Given** a disconnected graph, **When** a shortest path between components, an Eulerian circuit or a spanning tree is requested, **Then** each fails with a typed "disconnected" error; an odd-degree graph (the Königsberg bridges) or a directed graph fails with a typed "not Eulerian" error; an out-of-range vertex fails with a typed "bad vertex" error.

### User Story 2 - Graph-structured musical strategies (Priority: P1)

The composer wants five strategies whose notes expose their graph structure exactly.

**Acceptance Scenarios** (h = half a beat; scale positions = the key's scale pitches in the register, ascending):

1. **Given** `gc_degree_walk`, **When** it runs, **Then** one note per half beat starts on the middle scale position and every move is an edge of the scale-step graph (one or two positions) without immediately returning to the previous position.
2. **Given** `gc_chord_graph`, **When** it runs, **Then** each bar holds one diatonic triad in a fixed close voicing, the first and last bars are the tonic triad, and consecutive triads follow arcs of a fixed functional chord-transition graph.
3. **Given** `gc_path_motif`, **When** it runs, **Then** every bar opens with the same three-note motif shape at a new transposition and the notes between consecutive statements are the interior of a shortest path on the scale-step graph.
4. **Given** `gc_eulerian_phrase`, **When** it runs, **Then** the line repeats a ten-note phrase that uses every interval among five consecutive scale positions exactly once and returns to its start (an Eulerian circuit of the complete graph on five vertices).
5. **Given** `gc_spanning_tree_form`, **When** it runs, **Then** each bar states one of eight variants of a four-note motif, in the order in which a minimum spanning tree over the variants' distances grows from the original motif (repeating after eight bars).

### User Story 3 - Explicit failures, provenance, history (Priority: P1)

1. **Given** fewer than two bars, a register narrower than 12 semitones, fewer than seven scale pitches in the register, more than 8192 half-beat steps, fewer than four half beats per bar (path motif, spanning-tree form), or a non-heptatonic scale for the chord graph, **When** a strategy runs, **Then** it fails with a typed error; an unknown id fails with a typed error.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged and the catalog grows from 237 to 242.

### Edge Cases

- Grid: half a beat (an eighth in 4/4 and 3/4, a sixteenth in 6/8).
- The chord graph allows I -> I (tonic prolongation) so that two-bar requests remain feasible; every triad reaches the tonic within two chords.
- A shortest-path connector may be empty (adjacent or equal positions); the last note of each bar is held to the bar end.
- Without harmony the strategies are unaffected (they use scale positions; the chord graph generates its own triads).
- Context chords (locked or not) are only read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose distances, shortest paths, Eulerian circuits and spanning-tree growth order on small integer-weighted graphs, with typed errors `graph.bad_vertex`, `graph.disconnected` and `graph.not_eulerian`.
- **FR-002 `gc_degree_walk`** .. **FR-006 `gc_spanning_tree_form`**: as in User Story 2, scenarios 1-5.
- **FR-007 (common)**: category `graph`; `gc_chord_graph` for piano, chords, pad and strings roles, the others for lead; version 1; notes inside span and register, diatonic, on the half-beat grid, velocity 1-127, distinct pitches per onset, at most three notes per onset; deterministic per seed; every loop bounded by the graph size or the step count.
- **FR-008**: Typed strategy errors `graph.infeasible`, `graph.budget` and `graph.unknown_strategy`.
- **FR-009**: Each strategy's property fails for the other four and for `random_walk_melody`, `markov_order1`, `motif_sequence_up`, `motif_repetition`, `hp_circle_of_fifths` and `hp_descending_thirds` on at least one seed and context.
- **FR-010**: 118 baseline fingerprints and earlier fixtures unchanged; catalog 237 -> 242; the core stays free of the UI toolkit; no network.

### Key Entities

- **Graph**: vertices 0..n-1, directed or undirected multigraph, positive integer edge weights.
- **Scale-step graph**: scale positions with edges between positions one and two apart.
- **Chord-transition graph**: seven diatonic triads with functional arcs (fixed, original table).
- **Motif variant**: a four-note scale-offset vector derived from a shape by transposition, inversion or retrograde.

## Success Criteria *(mandatory)*

- **SC-001**: All graph operations agree with their oracles and every invalid graph fails with the expected typed error (100%).
- **SC-002**: For 5 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) the generic rules and each property hold (100%) with at least 2 distinct outputs per 5 seeds, and FR-009 holds.
- **SC-003**: Typed failures (100%); catalog 237 -> 242 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- The functional chord-transition table is an original summary of common-practice tendencies, not taken from a cited source; it is not claimed to be complete or style-neutral.
- Musical meaning is limited and stated per strategy in research.md; no aesthetic or perceptual claim is made.
- Non-goals: user-supplied graphs, weighted random walks learned from data, graph visualisation, any network access.
