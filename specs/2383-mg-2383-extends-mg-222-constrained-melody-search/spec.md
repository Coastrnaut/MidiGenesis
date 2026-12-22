# Feature Specification: MG-2383 constrained melody search: bounded oracle coverage and distinct Markov sets

**Feature**: `2383-mg-2383-extends-mg-222-constrained-melody-search` · **Created**: 2026-12-22 · **Status**: Draft
**Input**: ledger MG-2383 (rule-8 addition to the passed MG-222, source R8-110): AC-1 (residual after MG-222) "Bounded
search spec and feasible/infeasible oracle cover search subset; Markov training corpus, stochastic walks and expectation
set are distinct." Test backlog.r8_110.ac01.

## Clarifications

### Session 2026-12-22

Autonomous run: answers are documented reversible defaults (recommended options), not owner approvals.

- Q: Which exact parameters make up the bounded search space? → A: 1 to 3 cells; each cell's allowed pitches are one of six fixed sets ({60}, {63}, {60,62}, {61,65}, {60,64,66} and the empty set); leap limit 0, 1, 2 or 4; repeats allowed or not; no step flags. Size 2,064 problems (258 cell layouts x 4 leap limits x 2 repeat rules).
- Q: How long is the copy window for walks? → A: W pitches (W-1 intervals), default 8, chosen by the caller; W below 2 is refused.
- Q: Must walks also be kept apart from the expectation set? → A: Yes; a walk whose whole interval pattern equals an expectation sequence's is listed too.
- Q: Which seed does each solver use on each problem? → A: A fresh random stream with seed 1 per solver and problem, so results do not depend on enumeration order.
- Q: Is the report offered on the CLI or MCP? → A: No; it is a library function for tests and research tools only, with no new command, tool or schema.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every search answer is checked against an independent oracle over a stated space (Priority: P1)

As a maintainer of the constrained melody search, I want a written, finite space of small melody problems and an
independent brute-force answer to "does any line meet these rules?" for every problem in it, so that the exact
feasibility check and every MG-222 solver can be shown to agree with it on the whole space, not on a few examples.

**Why this priority**: MG-222 tested its oracle on chosen fixtures; the residual is coverage of a stated subset of the
search space, feasible and infeasible alike.

**Independent Test**: enumerate the whole stated space; for each problem compare the brute-force answer with the exact
feasibility check, and run each solver: a feasible problem must give a line meeting every rule, an infeasible one a
typed failure with no line.

**Acceptance Scenarios**:

1. **Given** the stated bounded space, **When** it is enumerated, **Then** it holds both feasible and infeasible problems
   (at least 10% of each) and its size equals the number stated in the space's definition.
2. **Given** any problem of the space, **When** the exact feasibility check runs, **Then** it agrees with the brute-force
   oracle.
3. **Given** a feasible problem, **When** each of the six MG-222 solvers runs with a fixed seed, **Then** it returns a line
   that the oracle's rule check accepts.
4. **Given** an infeasible problem, **When** each solver runs, **Then** it returns a typed failure and no line.

### User Story 2 - Training data, generated walks and the evaluation set are kept apart (Priority: P1)

As a researcher evaluating the Markov melody generator, I want a report that names any sequence shared between the
training corpus and the expectation (evaluation) set, and any generated walk that copies a long window of a training
sequence, so a claim about the generator is never measured on its own training data or on copies of it.

**Why this priority**: the residual asks that the three sets are distinct; without a check they can silently overlap.

**Independent Test**: a planted corpus and expectation set sharing one sequence is reported with that pair; a walk planted
as a copy of a corpus window is reported; three disjoint sets give a clean report.

**Acceptance Scenarios**:

1. **Given** an expectation set holding a sequence whose interval pattern equals a corpus sequence's, **When** the report
   runs, **Then** it names that corpus index and expectation index and is not clean.
2. **Given** a walk containing a window of W consecutive pitches whose intervals equal a window of a corpus sequence,
   **When** the report runs, **Then** it names the walk, the corpus sequence and the window start.
3. **Given** walks sampled with a fixed seed from a model trained on a corpus, and an expectation set disjoint from it,
   **When** the report runs, **Then** the shared count is 0 and the result is reproducible for the same seed.

### Edge Cases

- An empty corpus, walk list or expectation set gives a clean report for the pairs it cannot form.
- A sequence shorter than the copy window is never reported as a copy; a sequence of fewer than 2 pitches has no interval
  pattern and is never reported as shared.
- Transposed copies count as shared or copied (comparison is on intervals, as the Markov model learns intervals).
- The space excludes problems with no cells (MG-222 already refuses them as search.invalid).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The bounded space is defined by fixed, written parameters (1-3 cells, six pitch sets, leap limits 0/1/2/4,
  repeats on/off; 2,064 problems) and its size is stated; enumeration order is fixed. Each solver run uses a fresh
  stream with seed 1.
- **FR-002**: An independent oracle decides feasibility by trying every assignment, with no pruning shared with the
  MG-222 code, and checks a line against the MG-222 neighbour rules.
- **FR-003**: Over the whole space the MG-222 exact feasibility check equals the oracle.
- **FR-004**: Over the whole space each MG-222 solver (minimum-cost DP, forward checking, bidirectional, beam, uniform
  sampling, interval budget with a band that does not bind) returns an oracle-accepted line when feasible and a typed
  failure with no line when infeasible.
- **FR-005**: A distinctness report over (training corpus, walks, expectation set) lists every corpus/expectation pair
  with equal interval patterns, and every walk/corpus pair sharing a window of W pitches (W >= 2, default 8) with equal
  intervals, with the window start in each, and every walk/expectation pair with equal whole interval patterns; it is
  clean when all three lists are empty. W below 2 is refused with a typed error.
- **FR-006**: The report is a pure, deterministic library function (no CLI command, MCP tool or schema); sampling walks
  for it uses the existing Markov sampler.
- **FR-007**: No existing function's output changes: with no call to the new functions, every seeded output is
  byte-identical. No metric registry row, no CHART metric, Qt-free, offline, 0 USD.

### Key Entities

- **Bounded search space**: the fixed list of small melody problems with their parameters and stated size.
- **Oracle verdict**: feasible or infeasible for one problem, by exhaustive assignment.
- **Distinctness report**: shared corpus/expectation pairs, copied walk windows, clean flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_110.ac01 passes; 100% of the space's problems agree between oracle, feasibility check and the six
  solvers.
- **SC-002**: Planted faults caught: an exact feasibility check that wrongly answers one problem, a solver that returns a
  line for an infeasible problem, and a report that ignores the expectation set each make backlog.r8_110.ac01 fail.
- **SC-004**: The whole-space check finishes in under 10 seconds in a Release build.
- **SC-003**: The MG-222 tests (test_melody_search) and the MG-2287 tests (backlog.r8_014.*) still pass unchanged.

## Assumptions

- "Search subset" means a finite space small enough to enumerate exhaustively in a test (a few thousand problems).
- "Expectation set" is the held-apart set of melodies a Markov claim is measured on; the report is a tool for such
  checks, and no existing evaluation is rewired to call it.
- The seventh MG-222 strategy (rhythm-conditioned search) builds its own problem from a song context, not from a melody
  problem, so it is outside the bounded subset; its MG-222 tests stay as they are.
- The interval-budget solver is covered with a band wide enough never to bind, so its feasibility equals the plain rules.
