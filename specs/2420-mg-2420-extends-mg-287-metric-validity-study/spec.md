# Feature Specification: MG-2420 Extends MG-287 Metric validity study (directions, strata, per-track rhythm)

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2420-mg-2420-extends-mg-287-metric-validity-study`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2420: Extends passed MG-287 Metric validity study. AC-1 mark expected direction of a metric under each perturbation in metric details; AC-2 stratify metric change before ranking variants in the ranking report; AC-3 separate per-track rhythm from the combined pattern in the rhythm metric. Tests backlog.r8_147.ac01..ac03 with planted faults reverting to MG-287 behaviour."

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead, owner decisions 311 and 323): documented reversible defaults, not owner approvals.

- Q: How do the existing expectation words map to stated directions? → A: invariance "invariant" and "near-invariant" map to unchanged; known-groups "lower" maps to down and "unchanged" to unchanged; any other or missing word maps to "none stated".
- Q: How is the observed direction of a known-groups row decided? → A: From the sign of the median signed change (degraded minus original) across pieces: unchanged when |median| <= 1e-9 (known-groups rows carry no tolerance), else up or down.
- Q: Does the committed validity report change? → A: No. The new sections are an extension block written only when the validity tool is asked for it (new `extended` sub-command); the committed `validity-study.json` and the `check` route stay byte-identical (FR-005 reads "extension block" for "report version").
- Q: What is a stratum and when is it excluded? → A: A stratum is one prompt of the benchmark report; it is excluded when fewer than two arms have a value for the outcome in it.
- Q: Which metrics get the per-track rhythm reading? → A: The registered metrics whose family is the rhythm family (ids beginning `rhythm.`); any other id is refused with `validity.not_rhythm_metric`.

### Session 2026-12-23

- Q: How is the observed direction of a known-groups row decided, which has no tolerance? → A: Unchanged when the absolute median signed change is at most 1e-9; otherwise up or down by the sign; invariance rows keep their tolerance rule (reader acac, 2026-12-23, validity.md CHK003, requirements.md #6).

## User Scenarios & Testing *(mandatory)*

MG-287 states expectations before each no-listener check (invariance, known groups) and reports rank stability of
the benchmark arms. This feature makes three of those readings more useful without changing any metric value.

### User Story 1 - Expected direction per metric and perturbation (Priority: P1)

A reviewer reading one metric's details wants, for every perturbation the validity study applies (tempo change,
velocity change, pitch-shuffle degradation), the direction that was stated before the run (up, down or unchanged)
beside the observed direction and whether they agree.

**Why this priority**: AC-1; a validity row without its stated direction cannot be audited.

**Independent Test**: run the validity study on the synthetic reference set; every invariance and known-groups row
carries a stated direction from a fixed vocabulary, an observed direction and an agreement flag; a planted row whose
observed direction contradicts the stated one is marked as disagreeing.

**Acceptance Scenarios**:

1. **Given** the validity report, **When** a metric's rows are listed, **Then** each row shows the stated direction (up, down, unchanged), the observed direction and agreement.
2. **Given** a row whose stated direction is "unchanged" and whose largest change exceeds its tolerance, **Then** the observed direction is up or down and agreement is false.
3. **Given** a stored validity report without the new fields, **Then** it is read unchanged and readers take the old route.

---

### User Story 2 - Stratify metric change before ranking variants (Priority: P1)

A reviewer comparing benchmark arms wants the per-arm metric change computed inside each stratum (each prompt, so a
hard prompt does not dominate) before the arms are ranked, and both the pooled ranking and the stratified ranking
shown, with the number of strata each arm was ranked in.

**Why this priority**: AC-2; a pooled mean lets one stratum decide the ranking.

**Independent Test**: a planted benchmark where arm A wins one stratum by a large margin and loses the other three
by small margins; the pooled ranking puts A first and the stratified ranking (mean of within-stratum ranks) puts A
last; both are reported.

**Acceptance Scenarios**:

1. **Given** the planted benchmark, **Then** the report shows the pooled ranking, the stratified ranking and per-arm stratum counts, and they differ as planted.
2. **Given** a stratum with only one arm valued, **Then** it is excluded from the stratified ranking and counted as excluded.
3. **Given** no benchmark report, **Then** the stratified ranking is "not run", as rank stability is today.

---

### User Story 3 - Per-track rhythm beside the combined pattern (Priority: P2)

A reviewer looking at a rhythm metric wants to see, beside the song value computed on the combined onset pattern of
all tracks, the same metric read on each track alone, so a busy drum track that hides a static bass line is visible.

**Why this priority**: AC-3; the song-level rhythm value merges every track.

**Independent Test**: a two-track piece with a syncopated drum part and a bass on every beat; the rhythm metric
details show the unchanged combined value plus two per-track readings that differ as planted.

**Acceptance Scenarios**:

1. **Given** the planted piece and a rhythm-family metric, **Then** the details list the combined value (equal to the registry value) and one reading per pitched or drum track with notes.
2. **Given** a track with too few onsets, **Then** its reading is unknown with the reason.

### Edge Cases

- Perturbations with no stated expectation for a metric: stated direction "none stated", never counted as agreement.
- Ties in stratified ranks: mean rank, then arm id ascending.
- Rhythm metrics outside the rhythm family requested for per-track reading: refused with a clear error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each invariance and known-groups row MUST carry the stated direction (up, down, unchanged, none stated), the observed direction and an agreement flag; observed is "unchanged" when, for an invariance row, the largest absolute change is within its tolerance, and for a known-groups row, the absolute median signed change is at most 1e-9; otherwise up or down by the sign (AC-1).
- **FR-002**: The rank section MUST add, beside the pooled ranking, a stratified ranking: per stratum (prompt) rank the arms by mean metric value, then order arms by mean within-stratum rank; report per-arm stratum counts and excluded strata (AC-2).
- **FR-003**: For a rhythm-family metric, the details MUST list the unchanged combined value and per-track readings computed with the unchanged metric definition on single-track slices (MG-272 track slices) (AC-3).
- **FR-004**: No metric value, metric definition, registry row, stored score or CHART input changes. Making per-track rhythm a scored metric, or changing the rhythm metrics to read tracks separately, needs research or owner ruling and is out of this feature.
- **FR-005**: New fields are written in an extension block produced only on request; the committed validity report and stored reports replay unchanged, and a missing block takes the old route.
- **FR-006**: The studio metric details display is a split for the studio window slot; this feature delivers the report fields and the validity tool output.
- **FR-007**: Deterministic, offline, Qt-free; no human ratings are implied (MG-285 stays blocked).

### Key Entities

- **Direction reading**: stated, observed, agreement per (metric, perturbation).
- **Stratified ranking**: strata used, excluded strata, per-arm mean rank and stratum count.
- **Per-track reading**: track, value or unknown with reason, beside the combined value.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of invariance and known-groups rows carry the three direction fields; the planted contradicting row reads "disagree" (backlog.r8_147.ac01).
- **SC-002**: On the planted benchmark the pooled and stratified rankings differ exactly as planted (backlog.r8_147.ac02).
- **SC-003**: The planted two-track piece shows two per-track readings that differ and a combined value equal to the registry value (backlog.r8_147.ac03).
- **SC-004**: Each check fails with its planted fault (MG-287 behaviour: no direction fields, pooled ranking only, combined value only).
  Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.
- **SC-005**: All existing validity numbers (invariance, known groups, gaming, rank stability) are byte-identical apart from the added fields.

- **SC-006**: Producing the extension block adds under 2 seconds to a validity run on the synthetic reference set on the Windows machine of record.

## Assumptions

- Strata are prompts of the MG-286 benchmark report (the only grouping it carries).
- The CHART does not read the validity report; per-track readings are a diagnostic, not a metric.

## Notes

- **Needs research or owner ruling**: AC-3 read as "the rhythm metric itself separates tracks" would change metric values the CHART may read; only the diagnostic per-track reading is planned here.
- **Split (studio window slot)**: metric details display in src/gui.
