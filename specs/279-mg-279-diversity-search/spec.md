# Feature Specification: MG-279 Diversity search

**Feature Branch**: `worktree-agent-aa0a7f043a17cf4b0` (spec directory `279-mg-279-diversity-search`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-279 Diversity search: Implement novelty archive, quality-diversity grid and crowding as simple independently implemented research candidates. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Toy search oracle and diversity report. Use existing MidiGenesis code and preserve historical gates."

## Context

The round-1 evolution loop (MG-091) selects by score plus a diversity bonus and converges on one region of the
search space. This feature adds three published diversity-preserving search ideas as independent, opt-in
research candidates. They do not change the default composition or evolution path.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker.

- Q: What does each method's generation loop do? → A: Quality diversity: repeatedly pick a parent elite uniformly among filled cells (cell-index order) and evaluate one variation. Novelty: a population (seed plus variants) produces `populationSize` children per generation; novelty is computed over population plus children against the archive; children reaching the threshold join the archive; the next population is the `populationSize` most novel (stable order). Crowding: shuffle the population, pair neighbours, vary each parent once, apply the deterministic-crowding decision.
- Q: What does the final set contain? → A: Quality diversity: the elites in cell order. Novelty: the archive members (the final population when the archive is empty). Crowding: the final population.
- Q: How is the evaluation budget counted? → A: Every evaluation, including the seed and every refused variation, counts once. The search stops when the count reaches the budget, when cancelled, or when the optional time budget runs out. Grid statistics in the report cover every evaluated genome whenever a grid is configured, whatever the method.
- Q: How is "best" chosen and reported? → A: Highest fitness among all evaluated genomes; the first one wins ties; its identifier ("s0" for the seed, "e<n>" for the n-th evaluation) is reported.
- Q: Which descriptors are allowed for compositions? → A: Round-1 baseline metric ids only (the public catalog). Unknown values are 0.5 and documented. Other ids give `diversity.unknown_metric`. Defaults: melody.range_usage and rhythm.diversity.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Explore many different candidates, not one (Priority: P1)

A producer wants a set of candidates that differ in measurable character (for example melodic range and
rhythmic variety), each the best found for its character, instead of many near-copies of one winner.
Quality-diversity search keeps one elite per cell of a character grid and reports how much of the grid is
covered.

**Why this priority**: Diversity of candidates matters for browsing and for later refinement; the existing
loop has no notion of coverage.

**Independent Test**: on a toy problem with 100 genomes, each in its own grid cell, a complete search fills all
100 cells. The total fitness of the elites then equals an exactly computable value.

**Acceptance Scenarios**:

1. **Given** the toy problem and enough evaluations, **When** quality-diversity search runs, **Then** coverage is 100%, the quality-diversity score equals the exact sum, and every elite's fitness is its genome's fitness.
2. **Given** the same seed twice, **Then** the reports are identical.

---

### User Story 2 - Novelty search and crowding as alternatives (Priority: P2)

A researcher compares two other diversity mechanisms. Novelty search rewards being different from what was
already seen (archive). Deterministic crowding lets children compete only with their most similar parent, so
several niches survive.

**Acceptance Scenarios**:

1. **Given** a flat objective on the toy problem, **When** novelty search runs, **Then** it visits at least 60% of the grid and its archive holds pairwise distinct descriptors.
2. **Given** two equal peaks and a start between them, **When** crowding runs, **Then** the final population contains members at both peaks.
3. **Given** hand-computed fixtures, **Then** novelty values, grid cells and crowding decisions match the oracle exactly.

---

### User Story 3 - Diversity search on compositions with a report (Priority: P2)

The same searches run on compositions. Variations are MG-277 mutation operators, which honour locks.
Descriptors are round-1 baseline metric values from the public analysis catalog. A diversity report gives
evaluations, rejected variations, grid coverage, quality-diversity score, best fitness, the mean nearest
distance in descriptor space, and the MG-270 fingerprint duplicate rate and nearest distance of the final set.

**Acceptance Scenarios**:

1. **Given** a composition with a locked track, **Then** every final candidate is valid and the locked track is identical.
2. **Given** the same configuration and seed twice, **Then** the reports and candidates are identical.
3. **Given** an unknown metric or operator, **Then** a typed error.

### Edge Cases

- Descriptor of the wrong size or with non-finite values: `diversity.bad_descriptor`.
- Descriptor values outside the grid bounds: clamped into the edge cells.
- Variation refused (typed mutation error): counted as a rejected evaluation.
- Cancellation before start: empty result with stop reason "cancelled".
- Archive at capacity: no further additions.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Novelty archive: novelty of a descriptor is the mean Euclidean distance to its k nearest neighbours among the archive and the current population (itself excluded). With fewer than k neighbours the mean uses those available; with none it is infinite. A descriptor joins the archive when its novelty is at least the threshold and the archive is below capacity.
- **FR-002**: Quality-diversity grid: per dimension, bounds lo < hi and bins >= 1, at most 1 000 000 cells. A descriptor maps to bin floor((x - lo)/(hi - lo) * bins), clamped to the valid range, with row-major cell numbering. A cell keeps the first elite and replaces it only for strictly greater fitness. Coverage is filled cells over all cells; the quality-diversity score is the sum of elite fitness.
- **FR-003**: Deterministic crowding: children pair with parents so that the summed descriptor distance is smaller (straight pairing when equal). A child replaces its parent only when its fitness is strictly greater.
- **FR-004**: Search driver for any genome type (variation, fitness and descriptor supplied), with methods novelty, quality_diversity and crowding, an evaluation budget (every variation attempt counts), an optional time budget and cancellation. Deterministic per seed when no time budget is set.
- **FR-005**: Report: method, evaluations, rejected, generations, stop reason, final set size, archive size, grid cells / filled / coverage / quality-diversity score (when a grid is configured), best fitness and identity, mean nearest descriptor distance and number of distinct descriptors of the final set. It is serializable as canonical JSON and states that it is descriptor statistics, not a quality judgement.
- **FR-006**: Composition wrapper: variations are MG-277 operators (all, or a given list) on a given target; descriptors are baseline metric values (unknown values are 0.5). The report adds the MG-270 fingerprint duplicate rate and nearest distance of the final set.
- **FR-007**: Errors: `diversity.bad_config`, `diversity.bad_grid`, `diversity.bad_descriptor`, `diversity.bad_fitness`, `diversity.unknown_metric`, `mutation.unknown_op`.
- **FR-008**: Research candidates only: no existing composition or evolution path calls them. Qt-free and network-free.

### Key Entities

- **Descriptor**: vector of numbers describing a candidate's character.
- **NoveltyArchive**, **QdGrid** (cells, elites), **CrowdingDecision**.
- **DiversityConfig**: method, evaluations, population size, novelty settings, grid bounds and bins, seed, time budget.
- **SearchIndividual**: genome, fitness, descriptor, id, parent id, novelty.
- **DiversityReport**.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Toy quality-diversity: 100/100 cells, exact quality-diversity score, identical repeat runs.
- **SC-002**: Toy novelty search with a flat objective covers at least 60 of 100 cells within 1 500 evaluations.
- **SC-003**: Toy crowding keeps both of two equal peaks within 3 000 evaluations.
- **SC-004**: Composition search: 100% valid candidates, locked material identical, deterministic report.
- **SC-005**: Existing evolution tests and fixtures unchanged.

## Non-Goals

- No claim that diverse candidates are better music; no listening claims; no change to `evolve()`.

## Assumptions

- Descriptors used for compositions are normalized 0..1 baseline metric values.
- Quality-diversity selection picks a parent elite uniformly among filled cells (cell order).
