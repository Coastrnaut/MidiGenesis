# Feature Specification: MG-253 Multi-seed semantic diversity

**Feature Branch**: `worktree-agent-ac4a3719acb52cdd6` (spec directory `253-mg-253-multi-seed-semantic-diversity`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-253 Multi-seed semantic diversity: Evaluate each strategy across multiple keys/meters/ranges/seeds and compare semantics, not merely different hashes. For every registered strategy, measure semantic diversity across N seeds (8) on the catalog fixture with an order-aware descriptor (pitch-class / interval / onset features, reusing MG-270 fingerprint ideas), require that each strategy produces semantically distinct outputs across seeds (not only distinct hashes) and that no two strategies are near-duplicates under a stated threshold; report closest pairs honestly; strategies that are deterministic by design (seed-independent) must be declared as such in metadata and exempted explicitly with a reason. Coverage matrix over keys/meters/ranges (fixture D minor 4/4, E major 3/4, D minor 6/8, narrow register, no harmony) and an alias audit. Enforce via a Qt-free CTest with a generated report under docs/catalog. Acceptance: Coverage matrix and alias audit; unstable strategies disabled with reason. Use existing MidiGenesis code and preserve historical gates; no strategy added or removed, fixture hashes unchanged."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner
approval. No genuine blocker found.

- Q: Which seeds and how are thresholds justified? → A: Seeds 1..8 through the registry's normal per-id substream. Thresholds: classes merge below distance 0.10; open policy needs >= 4 classes of 8 and mean >= 0.25; near-duplicate pairs below 0.20. They were fixed after a recorded measurement spike (not committed) showed seed distances are bimodal (0 or > 0.3, only 6 of 292 strategies with a minimum in [0.10, 0.30)); the report prints every observed value so a reviewer can re-judge them.
- Q: How is the seed-set distance between two strategies defined? → A: Symmetric mean nearest-neighbour (Chamfer) distance: for each of A's 8 outputs the minimum distance to B's outputs, and vice versa, averaged over all 16 values. It is 0 when both produce the same set of materials, whatever the seed pairing.
- Q: Why did the descriptor gain sounding pitch classes, micro-timing, accent and duration classes? → A: A first measurement with attacked pitch classes, 16th-grid position, IOI and top interval only merged `gv_accent_redistribution`/`gv_swing_curve` (distance 0.000: they differ in accents and timing feel) and `vl_shortest_path`/`hp_pedal_point` (0.031: the pedal is sustained, not re-attacked). The final descriptor represents those dimensions; both v1 numbers are recorded in the report.
- Q: Where is the seed policy declared and what does "limited" mean? → A: In strategy metadata (registry), applied by one table in the catalog with a reason per strategy; output unchanged. "Limited" = the seed selects among a small fixed set of options by design (e.g. hemiola order, first voicing from a short ranked pool); verified as revised below (>= 2 distinct outputs, not meeting the open rule).
- Q: What counts as an unstable strategy and what happens to it? → A: Invalid output (outside span, register for pitched roles, velocity 1..127), different output for two identical runs, or an exception, in any of the 5 contexts x 8 seeds. The check fails unless the strategy is disabled with a recorded reason; if none is found, nothing is disabled and the report says so. A typed error result is a refusal, not instability.

- Q: How are accents classed and what does "limited" require, after implementation measurements? → A: Accent = top-note velocity against the output's median (ghost <= -12, normal, accent >= +12), because absolute velocity bins (velocity / 16) let a +-6 humanising jitter split one material into several classes (`bass_pedal` passed the open rule on jitter alone). "Limited" requires that the seed changes the output (>= 2 distinct fingerprints) without meeting the open rule; seeds that only humanise velocities or choose a register are limited, not open. Measured result: 218 open, 13 limited, 61 independent; closest pair 0.281.

## Baseline (before this feature)

292 registered strategies. Existing distinctness checks compare exact hashes only: `test_catalog::noAliases`
(two seeds on a shared stream) and MG-252's unique fixture outputs. Nothing measures whether different seeds give
musically different material, whether two strategies are near-duplicates under small differences, or how each
strategy behaves across keys, metres, registers and missing harmony. Strategy metadata does not say whether the
seed matters.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Seeds give musically different material (Priority: P1)

A composer who re-rolls the seed of a strategy expects a musically different result, not the same notes shifted
or a hash that differs only in an invisible detail; when a strategy is deterministic by design, the catalog says
so and why.

**Why this priority**: Core acceptance ("compare semantics, not merely different hashes").

**Independent Test**: Run every strategy with 8 seeds on the catalog fixture, compute the semantic descriptor
distance between every pair of seeds, and check each strategy against its declared seed policy.

**Acceptance Scenarios**:

1. **Given** a strategy with the default (open) seed policy, **When** run with 8 seeds, **Then** its outputs form at least 4 distinct semantic classes and the mean pairwise semantic distance is at least 0.25.
2. **Given** a strategy declared seed-independent, **When** run with 8 seeds, **Then** all outputs are identical; **and** a strategy whose outputs are all identical without that declaration fails the check.
3. **Given** a strategy declared seed-limited (a small seeded choice or non-semantic detail by design), **When** run with 8 seeds, **Then** the seed changes the output (>= 2 distinct outputs), the strategy does not meet the open rule, and its reason is recorded.
4. **Given** any declared exemption, **When** the report is generated, **Then** it lists the strategy, its policy and its reason.

---

### User Story 2 - No near-duplicate strategies (Priority: P1)

A maintainer needs evidence that no two strategies are semantically the same algorithm under different names.

**Independent Test**: Compute the symmetric seed-set distance between every pair of strategies; require it to be
at least 0.20 and list the 25 closest pairs.

**Acceptance Scenarios**:

1. **Given** all strategy pairs, **When** the set distance is computed, **Then** no pair is below 0.20 and the closest pairs are reported with their distances.
2. **Given** two hand-built strategies that differ only in an invisible way (same notes) in the self-test, **When** checked, **Then** they are flagged as near-duplicates.

---

### User Story 3 - Coverage matrix and alias audit (Priority: P2)

A reviewer sees, per strategy, how it behaves in five contexts (catalog fixture D minor 4/4; E major 3/4; D minor
6/8; narrow register 60-72; G major without harmony) over 8 seeds: valid output, typed refusal, or failure; and an
exact alias audit across all strategies, seeds and contexts.

**Independent Test**: The report's coverage matrix is generated; the check fails on any invalid output,
non-determinism or untyped failure in any context, and on any exact alias between two strategies.

**Acceptance Scenarios**:

1. **Given** a context where a strategy cannot work (e.g. voice leading without harmony), **When** it refuses with a typed error, **Then** the matrix records a refusal (not a failure).
2. **Given** a strategy that returns invalid output (outside span/register, bad velocity) or differs between two identical runs in any context, **Then** it is an unstable strategy: the check fails unless the strategy is disabled with a recorded reason.
3. **Given** two strategies producing identical output for the same seed and context, **Then** the alias audit fails.

### Edge Cases

- Empty output in a context: recorded as an "empty" cell; counts as a refusal only if the run returned a typed error.
- Strategies whose difference lies in timing feel or accents (groove family): the descriptor includes micro-timing and accent classes so they are not falsely merged.
- Sustained notes (pedals, drones): the descriptor uses sounding pitch classes at each onset, not only attacked notes.
- Fewer than 3 onsets: descriptor uses shorter shingles so the set is not empty.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST compute an order-aware semantic descriptor of a note list in a context: per onset, sounding pitch-class set relative to the key tonic, metric position, micro-timing class, accent class (top-note velocity against the median: ghost <= -12, normal, accent >= +12), duration class, inter-onset interval and top-line interval; shingles of 3 consecutive onset events; distance = 1 - Jaccard similarity of shingle sets.
- **FR-002**: Strategy metadata MUST carry a seed policy (open, limited, independent) with a reason for non-open policies.
- **FR-003**: The check MUST run every strategy with 8 seeds on the catalog fixture and enforce: open -> >= 4 semantic classes (distance < 0.10 merges) and mean pairwise distance >= 0.25; limited -> >= 2 distinct outputs and not meeting the open rule; independent -> all 8 outputs identical. Undeclared identical outputs fail.
- **FR-004**: The check MUST compute the symmetric seed-set distance for every strategy pair and fail if any is below 0.20; the report lists the 25 closest pairs.
- **FR-005**: The check MUST run every strategy in the 5 contexts with 8 seeds and record a coverage matrix (valid / typed refusal / empty), failing on invalid output, non-determinism or exceptions unless the strategy is disabled with a reason.
- **FR-006**: The check MUST audit exact aliases (identical output fingerprints of two strategies for the same seed and context) and fail on any.
- **FR-007**: The check MUST write/compare `docs/catalog/semantic-diversity.md` and fail when stale.
- **FR-008**: A negative self-test MUST show detection of: undeclared seed-independence, a false independence declaration, an open strategy with too few classes, a near-duplicate pair, an exact alias, and an unstable strategy.
- **FR-009**: Qt-free, every preset; no strategy added or removed; fixture hashes and the 118 baseline unchanged.

### Key Entities

- **Seed policy**: open | limited | independent, plus reason.
- **Semantic descriptor**: sorted set of shingle hashes.
- **Coverage cell**: strategy x context -> valid count, refusal count, empty count over 8 seeds.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of strategies satisfy their seed policy; every non-open policy has a reason in metadata and in the report.
- **SC-002**: The closest strategy pair is at least 0.20 apart, and the report shows the 25 closest pairs.
- **SC-003**: The coverage matrix has 292 x 5 cells, with 0 invalid outputs, 0 non-deterministic runs and 0 aliases.
- **SC-004**: The self-test detects 100% of the planted defects.
- **SC-005**: The check runs in under 60 s Release and 600 s Debug.

## Assumptions

- "Semantically distinct" is measured by the stated descriptor; it is a structural similarity measurement, not a perceptual or listening claim.
- Seed independence is a property of the algorithm (deterministic mapping of context and parameters); declaring it does not change output.
- "Disabled with reason" applies only to strategies found unstable (invalid output or non-determinism); a typed refusal in an unsuitable context is not instability.
