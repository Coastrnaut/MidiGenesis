# Feature Specification: MG-273 Metric calibration

**Feature Branch**: `worktree-agent-ace89066549200fa2` (spec directory `273-mg-273-metric-calibration`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-273 Metric calibration: Use original/admissible reference music, genre-specific target distributions and sensitivity sweeps. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Held-out calibration, no maximize-everything objective; confidence reported. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (read-only, offline, synthetic original references only; human evidence stays pending; the protocol's held-out prompts are never read).

- Q: What is the reference set and how is it split? → A: Three styles (`common_practice`, `pop_rock`, `electronic`, the style names already used by the advisory table), twelve original hand-constructed pieces per style (variant 0..11, varying tonic, progression, melody pattern and density by fixed rules), each labelled "synthetic original fixture (MG-273); not a corpus; no human ratings". Split fixed before calibration: variant % 4 == 3 is held-out (3 per style), the rest calibration (9 per style). Callers may pass their own labelled set.
- Q: How are distributions and bands defined? → A: Per style and symbolic metric (registry minus the audio family), over known calibration values: counts (total, known), min, max, mean and quantiles q10, q25, q50, q75, q90 by linear interpolation (Hyndman and Fan 1996 definition 7). Band = [q10 - 0.02, q90 + 0.02] clamped to 0..1. Fewer than 5 known values -> status insufficient, no band (interpretation falls back to the advisory range).
- Q: How is confidence reported? → A: Target confidence = (known / total) x min(1, known / 30) x mean metric confidence of the known values; 0..1, below 1 for samples under 30. Held-out coverage = held-out known values inside the band / held-out known values (per target, and pooled over all banded targets); reported with the number of held-out values.
- Q: How is the calibrated fit defined so nothing is maximized blindly? → A: fit(v) = 1 when low <= v <= high; otherwise max(0, 1 - d / w), d = distance to the nearest band edge, w = max(0.1, high - low). Unknown values and insufficient targets have no fit. The fit is a distance to the reference band, never a quality score.
- Q: What do sensitivity sweeps do and which errors exist? → A: Perturbations on a copy of the piece, step k = 0..steps (1 <= steps <= 12): transpose +k semitones (pitched tracks only, clamped 0..127), tempo x (1 + 0.1k), velocity x (1 - 0.06k) (clamped 1..127), thinning removes notes whose per-track index i has i % 8 < k (k <= 7 effective). Per metric: values per step (unknown flagged), max |change| from step 0 over known steps, class invariant (< 1e-9), sensitive, or unknown. Errors: `calibration.empty_reference` (a style without calibration pieces or no references), `calibration.duplicate_reference` (id repeated, which includes the same id in both splits), `calibration.bad_options` (steps outside 1..12).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Style-specific target distributions from admissible reference music (Priority: P1)

A producer interpreting metric values wants to know what values are typical for the style they are working in,
instead of the documented, uncalibrated advisory ranges. The product derives, per style and per metric, the
distribution of values observed on a labelled set of admissible reference pieces (original, synthetic,
hand-constructed pieces written for this project; no corpus, no copied music, no human ratings) and turns it into
a two-sided target band with a reported confidence.

**Why this priority**: Every later ranking and critique feature needs targets that are not "higher is better".
Calibrated bands replace guesses with a documented, reproducible derivation while staying honest about how little
reference material exists.

**Independent Test**: calibrate on the built-in synthetic reference set; every (style, metric) target reports the
number of reference values used, quantiles, a band, and a confidence below 1; the provenance of every reference
piece states it is a synthetic original fixture.

**Acceptance Scenarios**:

1. **Given** the reference set, **When** calibrated, **Then** each style has a target distribution for every symbolic registered metric with its sample size, quantiles, band and confidence.
2. **Given** a metric that is unknown on most reference pieces, **When** calibrated, **Then** its target is marked insufficient (no band) instead of being derived from too few values.
3. **Given** the same reference set twice, **When** calibrated, **Then** the results are identical.

---

### User Story 2 - Held-out check of the calibration (Priority: P1)

A reviewer wants evidence that the bands are not just a description of the very pieces they were fitted on.
Reference pieces are split, before calibration, into a calibration part and a held-out part; bands are derived
only from the calibration part, and the report states how many held-out values fall inside the bands.

**Acceptance Scenarios**:

1. **Given** the split reference set, **When** calibrated, **Then** changing or removing a held-out piece leaves every band unchanged, and the held-out coverage is reported per target and overall.
2. **Given** a reference id that appears in both parts, **Then** calibration is refused with an explicit error.
3. **Given** a style with no calibration piece, **Then** calibration is refused with an explicit error.

---

### User Story 3 - No maximize-everything objective (Priority: P1)

A product owner must be sure that calibrated targets never turn into "push every metric to its maximum".
The calibrated fit of a value is highest inside the band and falls off on both sides; a piece with every metric at
its maximum does not fit better than a piece at the reference medians.

**Acceptance Scenarios**:

1. **Given** the calibrated profile, **Then** the fit of a value above the band is lower than the fit at the band, for every target whose band ends below the maximum.
2. **Given** the calibrated profile, **Then** a vector of maximum values has a lower mean fit than the vector of reference medians.

---

### User Story 4 - Sensitivity sweeps (Priority: P2)

A metric developer wants to know which metrics react to a controlled change of a piece (transposition, tempo,
velocity scaling, note thinning) and which stay invariant, to document what each metric can and cannot detect.

**Acceptance Scenarios**:

1. **Given** a reference piece and a transposition sweep, **Then** transposition-invariant metrics report zero change and the sweep lists the per-step values of every metric.
2. **Given** a velocity sweep, **Then** pitch-only metrics are reported invariant and at least one velocity-based metric is reported sensitive.
3. **Given** an invalid number of steps, **Then** the sweep is refused with an explicit error.

### Edge Cases

- Unknown metric values are excluded from distributions and counted; they are never treated as zero.
- A band whose quantiles coincide (all reference values equal) still has a small positive width.
- Audio preview descriptors describe renders, not compositions; they are listed as not calibrated.
- Styles with no calibrated target for a metric fall back to the existing advisory ranges when interpreting.
- The sealed held-out prompt set of the evaluation protocol is never read or used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Provide a labelled reference set of original synthetic pieces for at least three styles, each piece carrying an id, a style, a split (calibration or held-out) and a provenance statement.
- **FR-002**: Derive, per style and symbolic metric, a target distribution (counts, quantiles, mean, band) from calibration-split values only.
- **FR-003**: Report a confidence per target derived from sample size, known fraction and metric confidence; report held-out coverage per target and overall.
- **FR-004**: Provide a calibrated fit that is highest inside the band and decreases on both sides; unknown values have no fit.
- **FR-005**: Provide sensitivity sweeps (transposition, tempo, velocity, thinning) reporting per-step values, maximum change and an invariant/sensitive classification per metric.
- **FR-006**: Refuse empty calibration parts, overlapping or duplicate reference ids and invalid options with explicit errors.
- **FR-007**: Existing metric values, the registry, the advisory style table and the frozen baseline are unchanged.
- **FR-008**: Results are deterministic and exportable as a machine-readable report.
- **FR-009**: Reference set, split, quantiles, band, confidence, coverage, fit, sweep definitions and error codes exactly as in Clarifications.

### Key Entities

- **Reference piece**: id, style, split, provenance, composition.
- **Target distribution**: style, metric, counts, quantiles, band, confidence, held-out coverage.
- **Calibration profile**: all targets plus the summary (styles, pieces per split, overall held-out coverage).
- **Sensitivity sweep**: perturbation, steps, per-metric values and classification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of symbolic registered metrics have a target or an explicit insufficient-data status for each of the three styles.
- **SC-002**: Bands are byte-identical when any held-out piece is modified; held-out coverage is reported.
- **SC-003**: For every target whose band ends below the maximum, the fit at the maximum is lower than inside the band; the maximum vector's mean fit is lower than the median vector's.
- **SC-004**: Every target confidence is between 0 and 1 and below 1 for the built-in set (small synthetic sample).
- **SC-005**: Baseline 0 differences; registry count and existing metric tests unchanged.

## Assumptions

- "Admissible reference music" is satisfied by original synthetic pieces written for this project; no external corpus is available or used. Bands therefore describe these synthetic pieces, not real-world genres, and are labelled accordingly.
- No human ratings or listening data are used or implied; human evidence for the protocol stays pending.
- Non-goals: no quality score, no automatic composition change, no audio calibration, no use of the protocol's held-out prompts.
- Read-only analysis; offline; no new dependency.
