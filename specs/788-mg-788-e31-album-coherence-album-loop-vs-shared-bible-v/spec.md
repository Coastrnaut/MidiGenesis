# Feature Specification: E31 album coherence: album loop vs shared bible vs independent songs (MG-788, pre-build)

**Feature Branch**: `feat/mg-763-788-auto-album-impl`

**Created**: 2026-12-06

**Status**: Draft (pre-build; run of record pending MG-769)

**Input**: MG-788 (R6-104), preregistered entry E31 (docs/lab/round6/experiments-r6.md#e31, entry sha256
`ceabaae62953378e1e32555bdf5544555000259620484253369319365bf52d03`), weight contrast, claim family C18-R2, moves
C18-R2 (paper reasons C18-R1..R4). Pre-build under CLAUDE.md schedule rule 1: the open predecessor is MG-769 (evidence
build R6-230); MG-768 (`studio auto album`, R6-103) lands in the same group branch; the album commands (`album
motif-map`, `album relations`, `album sequence`, `album duplicates`, `album arc`) are on main. Question (E31): does
the autonomous album loop raise held-out cross-track motif links above chance relative to a shared bible alone,
without lowering within-album diversity, and is its chosen order better than other orders on the relation plan?

## Clarifications

### Session 2026-12-06

- Q: How does E31 relate to the removed E12 entry? → A: E12 is removed; E31 owns the shared-bible vs independent-songs contrast (B vs C), analysed once paired by album brief, with the MG-630 detector reported beside the all-voices one; R6-057 keeps only the arc command and the order-profile catalogue used for the order percentiles (FR-005).
- Q: Is the primary detector independent of the loop's objective? → A: Not fully: one detector library. The loop optimises declared bible-motif coverage (R6-099); the primary is a motif-agnostic all-voice fingerprint link query (R6-019); a secondary uses the R6-219 contour representation, which the loop never reads; the result states the limitation (FR-007).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data labelled with model and date; the mock arm is a pipeline check (FR-012).
- Q: How are the related-by-construction song pairs handled (research ruling 2026-12-06)? → A: main-02/main-03 and main-13/main-15: the primary is reported without albums containing either pair, plus a sensitivity analysis with them (FR-006).
- Q: Where do the album briefs come from? → A: R6-004 has no album-brief fixtures; 24 album briefs of 6 tracks are derived from the 24 R6-004 songs in frozen rotation (album i = songs i..i+5 mod 24, in that order), recorded as a deviation (the R6-104 plan text says 12 briefs, the entry says 24; the entry wins) (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Primary contrast A vs B on held-out links over chance (Priority: P1)

The research lead reads one registered result: per album brief (seed mean), the held-out cross-track motif link rate
minus its chance baseline for arm A (album loop) minus arm B (shared bible, songs realised independently), its raw p,
estimate, interval and MDE, and the outcome word (`support`, `null`, `contrary` or `not_estimable`) decided by the
entry's support predicate and falsifier. The product is reached only through `midigenesis_ws studio` commands.

**Why this priority**: it is the entry's single registered primary (family C18-R2).

**Independent Test**: `research.r6_e31` runs the analysis on a simulated studio CLI with planted album outputs.

**Acceptance Scenarios**:

1. **Given** planted outputs where A has more held-out links over chance than B on every brief, **When** the analysis
   runs, **Then** the outcome is `support` with a positive shift and raw p < 0.05.
2. **Given** equal A and B link rates, **When** the analysis runs, **Then** the outcome is `null` and the MDE is stated.
3. **Given** A below B on every brief, **When** the analysis runs, **Then** the outcome is `contrary`.
4. **Given** a build without `studio auto album`, **When** the analysis runs, **Then** the outcome is `not_estimable`
   with a reason and coverage table.

---

### User Story 2 - Secondaries on the same albums (Priority: P2)

The lead reads the secondaries computed once from the same albums: B vs C and A vs C on the primary metric, A minus B
on the contour link rate, order percentiles (B's classic-v1 order and A's chosen order among all 720 orders),
album-plan conformance for A, B and C, within-album diversity A vs C as a non-inferiority check (margin 0.05),
near-duplicate pairs per album and evaluations used.

**Why this priority**: the paper's shared-bible vs independent-songs number is owned here (former E12 removed).

**Independent Test**: planted albums in `research.r6_e31`.

**Acceptance Scenarios**:

1. **Given** planted B and C outputs, **When** the analysis runs, **Then** the B vs C contrast is reported once, paired
   by album brief, with its raw p under its id.
2. **Given** an album whose briefs contain a related-by-construction song pair, **When** the analysis runs, **Then**
   the primary excludes that album and a sensitivity analysis including it is reported beside the primary.
3. **Given** a planted diversity drop of A below C by more than 0.05, **When** the analysis runs, **Then** the
   non-inferiority check fails and is reported as a trade-off, never as the falsifier.
4. **Given** a crashing call, **When** the analysis runs, **Then** the cell is excluded and listed.

---

### User Story 3 - Registered run of record (Priority: P1, open)

The lead runs E31 through the R6-002 runner on the R6-230 evidence build from a clean tree and commits the result.

**Why this priority**: pass of the feature; it waits for MG-769 (pre-build).

**Independent Test**: `research.r6_e31` also dry-runs the real entry bounded to one album brief and one seed with the
slot binaries (never of record).

**Acceptance Scenarios**:

1. **Given** the slot binaries, **When** the bounded dry run runs, **Then** the manifest mode is `dry`, the result has
   an outcome word and every arm ran.
2. **Given** the evidence build after MG-769, **When** the run of record runs, **Then**
   docs/lab/engineering/rounds/round6/results/E-31/ holds the result (open task).

### Edge Cases

- An album brief whose songs include a related-by-construction pair (main-02/main-03, main-13/main-15) is out of the
  primary and in the sensitivity analysis.
- A detector query that is not measured (too few notes) for a pair is counted, not imputed.
- A track that fails to realise excludes its album cell (technical failure) and is listed.
- Fewer than the registered units observed: `not_estimable` with the coverage table.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST call the product only through `midigenesis_ws studio` commands with JSON in and out
  (`auto album`, `album create`, `album add-track`, `album motif-map`, `album relations`, `album sequence`,
  `album duplicates`, `album arc`, and `export` to keep songs for listening), through the
  R6-002 runner.
- **FR-002**: Units: 24 album briefs x 3 seeds x 6 tracks per arm; album brief i holds R6-004 songs i..i+5 (mod 24) in
  that order (a recorded deviation: no album-brief fixtures exist). Arms per album brief x seed: A album loop; B shared bible, songs realised independently, sequenced by
  classic-v1; C independent songs without a bible, sequenced by classic-v1; D all 720 orders of the arm-A songs.
- **FR-003**: Primary: per album brief, the seed mean of the held-out cross-track motif link rate minus its chance
  baseline, A minus B, analysed as registered in E31 (the plan copies the entry's fields unchanged).
- **FR-004**: Outcome: `support`, `null` or `contrary` by the entry's support predicate and falsifier on the raw
  analysis (Holm runs later, once, in the evidence pack); `not_estimable` with a reason and coverage table when a
  command is missing or fewer than the registered units are observed; the raw p of the primary is always recorded.
  `not_run` (a runner refusal) is reported as a blocker naming the cause.
- **FR-005**: Secondaries as listed in E31, each contrast's raw p recorded once under its id; the diversity check is
  measured on a representation disjoint from the primary's fingerprints and a failure is a trade-off, not the
  falsifier. B vs C is reported once here (E12 removed) with the MG-630 detector beside the all-voices
  one.
- **FR-006**: Related-by-construction pairs (main-02/main-03 and main-13/main-15, research ruling 2026-12-06): the
  primary is reported without albums containing them, plus a sensitivity analysis with them.
- **FR-007**: The result states the limitation that the primary detector is held out from the loop's objective but is
  not an independent detector (one detector library).
- **FR-008**: Outputs: result.json with outcome, primary and secondaries; per-album tables beside it; every song
  realised is kept under out/ per the runner's song rule (paths and hashes only committed).
- **FR-009**: `research.r6_e31` MUST test the analysis on a simulated studio CLI with planted albums covering stories
  1-2 and refuse network and process modules in the analysis, and dry-run the real entry bounded to one album brief
  and one seed with the slot binaries (never of record), printing `skip: ...` when `midigenesis_ws` is absent.
- **FR-010**: The run-of-record task stays open with a divergence note: pass needs the frozen-build run after MG-769.
- **FR-011**: The feature's own test runs are recorded under `.autonomy/evidence/MG-788/` (command, exit code, log
  sha256, revision; gitignored, never committed).
- **FR-012**: Offline only: zero outbound connections, 0 USD, no provider call, no silent provider fallback; LLM
  evidence only from recorded data labelled with model and date; the mock arm is a pipeline check, never a model
  result.

### Key Entities

- **Album cell**: album brief, seed, arm; track order; per-pair link results; conformance; diversity.
- **Order row**: album brief, seed, order, relation-plan score, percentile.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On each planted album set (A better, tie, A worse, missing command) the analysis gives the registered
  outcome.
- **SC-002**: No album containing a related-by-construction pair enters the primary.
- **SC-003**: The analysis makes no network or process call and contacts no provider (0 outbound connections, 0 USD).
- **SC-004**: `ctest --preset windows-msvc-release -R "^research\.r6_e31$"` passes (1 test).

## Assumptions

- R6-004 has no album-brief fixtures; album briefs are derived from the 24 R6-004 songs (FR-002, recorded deviation).
- No live or paid model arm (optional extension, needs a new owner cap).
