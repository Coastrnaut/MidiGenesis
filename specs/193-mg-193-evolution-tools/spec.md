# Feature Specification: MG-193 Evolution tools

**Feature Branch**: `worktree-agent-aff244ded4e2b1d4b` (spec directory `193-mg-193-evolution-tools`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-193 Evolution tools: Expose candidate generation, ranking, mutation, recombination and bounded search. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Budget caps, lineage and deterministic replay. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What are the tools, classes and capabilities? → A: `evolve.operators` (read_only, `catalog.read`: mutation catalog,
  crossover kinds, refinement methods); `evolve.rank`, `evolve.mutate`, `evolve.recombine`, `evolve.refine` (read_only,
  `score.read`; previews on copies); `evolve.search` (candidate_write, `candidate.write` + `score.read`).
- Q: What does the search change and how is it stored? → A: A genome assigns to each gene (part, section or bar range, 1..8
  allowed registered strategies) one strategy and one seed. It is expressed as one MGL transaction (`adjust_track {engine}` +
  `regenerate_phrase {seed, region}` per gene) applied to a copy of the target for evaluation (locks and base revision enforced; a
  refused transaction is a rejected evaluation, counted). The `keep` best (1..4) distinct genomes are stored with
  `createCandidate` using the same transaction; the transaction JSON is returned in full so `candidate.create` can replay it.
- Q: What are the caps? → A: genes 1..4, strategies per gene 1..8, objectives 1..8, `population` 2..16, `generations` 1..8,
  `max_evaluations` 1..64 (hard cap; counting rejected evaluations), `keep` 1..4, refinement `iterations` 1..100, mutation/crossover
  one application per call. The search also stops at the tool deadline (stop reason `deadline`; replay not guaranteed then; otherwise
  `budget` or `generations`).
- Q: How do selection, mutation and recombination work? → A: Individuals are ranked with the MG-274 ranking on the stated
  objectives (incomparable unknown policy); parents by binary tournament on rank; recombination (probability 0.5 when the population
  has at least two members) takes each gene from either parent; mutation changes one gene's seed (probability 0.7) or strategy;
  survivors = best `population` of parents + offspring by rank. Ids `i<n>` in evaluation order; lineage lists every evaluated
  individual with `parents` and `operation` initial|mutation|recombination. All draws come from `RandomStream(seed)`.
- Q: What do previews return and how are locks guaranteed? → A: `evolve.mutate` applies one MG-277 operator to a copy (track index
  or automatic, start bar, bars, seed) and returns the mutation report (region, parameter, changed/added/removed note ids bounded to
  256 each); `evolve.recombine` runs an MG-278 crossover between two versions and returns spans, origin counts per parent, repairs
  and transpose; `evolve.refine` runs MG-280 refinement (hill climb, beam, annealing or Pareto) of a region against the objectives'
  preference score with a proposal budget and returns the summary and changed-note counts. The library operators honour track,
  note, chord and section locks; tests check locked material is identical in the previews.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run a bounded search that produces replayable candidates (Priority: P1)

Claude asks for a small, bounded search over regenerations of chosen regions of an opened project (which strategy and seed to
use for each region), scored against stated objectives. The search never exceeds its evaluation budget, population size or
generation count; every evaluated individual records its parents and the operation that produced it (initial, mutation or
recombination); the best few are stored as temporary candidates through the transactional change mechanism (locks and base
revision respected; nothing written to disk). Running the same request again gives the same individuals, lineage and candidates,
and each stored candidate can be recreated exactly from its recorded change.

**Why this priority**: "Budget caps, lineage and deterministic replay" is the acceptance.

**Independent Test**: Run searches with small budgets; count evaluations (never above the cap); check every individual's parents
exist earlier in the lineage; repeat the request and compare results byte for byte; recreate each stored candidate from its
recorded change and compare revisions; lock a searched part and check the search refuses or rejects without storing anything.

**Acceptance Scenarios**:

1. **Given** a budget of N evaluations, **Then** at most N individuals are evaluated and the result states why the search stopped.
2. **Given** any individual, **Then** its parents are earlier individuals and its operation is one of initial, mutation, recombination.
3. **Given** the same request twice in fresh sessions, **Then** lineage, scores and candidate revisions are identical.
4. **Given** a stored candidate's recorded change, **When** it is applied again to the project, **Then** the same revision results.
5. **Given** a locked part or a stale revision, **Then** nothing is stored and the reason is typed.

---

### User Story 2 - Rank versions on stated objectives (Priority: P1)

Claude ranks the project and several candidates on objectives (more, less, target band) and sees fronts, crowding, the weighted
preference within a front and which objectives were unknown, stated as a ranking on those objectives only.

**Independent Test**: Rank a project and candidates; results equal the library's multiobjective ranking.

**Acceptance Scenarios**:

1. **Given** versions and objectives, **Then** fronts, order and archive equal the library's ranking.
2. **Given** an invalid objective or an unknown version, **Then** a typed refusal.

---

### User Story 3 - Preview mutation, recombination and local refinement (Priority: P2)

Claude previews one catalog mutation (motif, rhythm, harmony, arrangement, expression families) on a region of a project,
a recombination of two versions (section, phrase, rhythm, harmonic or motif crossover with note provenance), or a bounded local
refinement, all seeded and bounded, without changing anything. Locked material is never changed.

**Independent Test**: Preview each with seeds; reports equal the library's on copies; locked material unchanged; same seed gives
same report; the project revision is unchanged.

**Acceptance Scenarios**:

1. **Given** a mutation operator and region, **Then** the changed, added and removed notes are reported and locked notes are never
   among them.
2. **Given** two versions and a crossover kind, **Then** provenance spans and note-origin counts are reported.
3. **Given** a refinement with a proposal budget, **Then** no more proposals than the budget are made and the stop reason is given.

### Edge Cases

- Budget smaller than the population: the initial population is truncated to the budget.
- Every individual rejected (e.g. locked part): no candidate stored; result reports rejections.
- Candidate store limit reached: typed refusal after the search with nothing partially stored.
- Deadline reached: the search stops early with stop reason "deadline" (replay is then not guaranteed; stated).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST run a bounded search over region regenerations (genes: part, region, allowed strategies) with
  explicit seed, population, generations and evaluation budget, using mutation and recombination of genomes and multiobjective
  ranking against stated objectives.
- **FR-002**: Every evaluated individual MUST carry an id, parent ids, operation, genome and objective values (lineage).
- **FR-003**: The best individuals (up to a stated number) MUST be stored as workspace candidates only through the transactional
  change mechanism; each records its exact change for replay.
- **FR-004**: Identical requests MUST give identical results (deterministic replay) whenever the search stops on its budget.
- **FR-005**: The server MUST rank a project and candidates on objectives with the library's multiobjective ranking.
- **FR-006**: The server MUST preview catalog mutations, crossovers and local refinements on copies, seeded and bounded.
- **FR-007**: All tools respect locks; previews and ranking are read-only; only the search writes (candidates); no shell, file,
  network or process capability; hard caps on population, generations, evaluations, proposals and stored candidates.

### Key Entities

- **Gene**: part, region (section or bar range), allowed strategies.
- **Genome**: per gene a strategy and a seed.
- **Individual**: id, parents, operation, genome, objective values, front, rejection reason.
- **Search report**: evaluations, rejected, generations, stop reason, budget, stored candidates with their recorded change.
- **Previews**: mutation report, crossover provenance, refinement summary.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of searches the number of evaluations is at most the budget and at most population × (generations + 1).
- **SC-002**: 100% of individuals have parents that appear earlier in the lineage (or none for initial individuals).
- **SC-003**: 100% of repeated searches give identical lineage and candidate revisions; 100% of stored candidates are recreated
  exactly from their recorded change.
- **SC-004**: Ranking and previews equal the library's in 100% of checked cases; locked material is never changed; existing tests
  stay green in Debug, Release and core-only builds.

## Non-goals

- No unbounded or background evolution, no neural models, no automatic application to the project (candidates only), no new
  operators, no audio.

## Assumptions

- MG-183..MG-192 exist; the generator registry, MGL transactions, multiobjective ranking (MG-274), mutation catalog (MG-277),
  crossover catalog (MG-278), diversity measures (MG-279) and local refinement (MG-280) are reused unchanged.
