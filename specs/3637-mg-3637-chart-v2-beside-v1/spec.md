# Feature Specification: MG-3637 · CHART v2 computed beside v1

**Feature Branch**: `feat/mg-3637-chart-v2`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decisions 150 ("Build a fairer v2 beside v1") and 158 ("Compute both, decide later"). Background:
engineering's round-3 answer §15, research's round-3 assessment §15 and Codex round 3 §15 (steer dialogue, private).

## Clarifications

### Session 2026-12-17

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: Which lanes count as pitched lanes for v2 role and velocity? → A: The same lanes v1 treats as pitched after the
  weight profile's analysis-only lane class (MG-3636): drum, percussion and unpitched-sound lanes are excluded, in O and
  in the candidate alike.
- Q: Where do the v2 composite's other terms come from? → A: From the v1 report of the same run, after v1's own unknown
  rules (lead-lane melody averaging, unsupported metrics, unknown key); only the two v2 terms differ.
- Q: Is v1-v2 agreement across the 200 titles part of this feature? → A: No. Each report gives per-title differences
  (v2 minus v1); corpus agreement (for example rank agreement and the list of titles crossing 0.90 under one version
  only) is computed in the later run after the gate.
- Q: What happens when the candidate has fewer than two pitched lanes but O has two or more? → A: v2 role is still
  computed: the candidate's silent lanes are missing and their pairs credit 0, so v2 role is a number even where v1 role
  is unknown.
- Q: Which percentile and median rules does v2 use? → A: Exactly v1's: the median is the upper middle pitch of the
  lane's notes and P5/P95 are the sorted velocities at floor(0.05n) and min(n-1, floor(0.95n)).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Score a title under v1 and v2 side by side (Priority: P1)

A reviewer analyses a candidate chart together with its original (O). The report keeps every v1 value exactly as
before and adds a separate, named CHART v2 block: the range-aware role term, the per-lane velocity term, the v2
composite under the same weight profile, and the difference from v1 for each term and for the composite.

**Why this priority**: The owner picks the official version later. Both must exist on the same inputs, with v1
untouched, before that choice can be made.

**Independent Test**: Analyse a fixture pair (candidate, O) and check that the v1 part of the report is byte-identical to
the report without O, and that the v2 block names its version and definition hash.

**Acceptance Scenarios**:

1. **Given** a candidate chart and no O, **When** it is analysed, **Then** the report is byte-identical to today's report
   (no v2 block).
2. **Given** a candidate chart and its O, **When** it is analysed, **Then** the v1 fields are unchanged and a `chart_v2`
   block reports version `mg.chart.v2/1`, the definition hash, the v2 role term, the v2 velocity term, the v2 composite
   and the v1-v2 differences.
3. **Given** an O that is not a readable chart of the same dialect, **When** it is analysed, **Then** the request is
   refused with a named error and no partial v2 block.

---

### User Story 2 - Role separation beyond O earns nothing (Priority: P1)

The reviewer moves a lane an extra octave away from another lane. Under v1 the role term rises; under v2 each pair's
distance is credited only up to O's distance for that pair.

**Why this priority**: This is the lever behind the revoked titles; v2 role is the main candidate.

**Independent Test**: A fixture whose candidate pair distance exceeds O's must score the same v2 role as O itself.

**Acceptance Scenarios**:

1. **Given** a candidate whose lane pair is 24 semitones apart where O's is 12, **When** analysed, **Then** that pair's
   credit is 12 semitones and the v2 role is no higher than O's own v2 role.
2. **Given** a lane O has that the candidate lacks, **When** analysed, **Then** the lane is listed as missing, each of its
   pairs credits 0 and keeps its weight (no redistribution).
3. **Given** a candidate lane O does not have, **When** analysed, **Then** it is listed as extra and is not scored.

---

### User Story 3 - Per-lane velocity against frozen O bands (Priority: P1)

Each eligible lane's candidate P5-P95 span is credited only where it lies inside O's P5-P95 band for that lane, so
ghost notes below O's band and pinned accents above it earn nothing. Sparse and zero-span lanes are listed separately.

**Why this priority**: The velocity span is the main modelled bottleneck; v2 must stop rewarding widening beyond O.

**Independent Test**: A fixture lane whose candidate velocities widen beyond O's band must credit exactly O's band.

**Acceptance Scenarios**:

1. **Given** a lane with O band 60..100 and candidate span 10..127, **When** analysed, **Then** that lane credits 40/127.
2. **Given** a lane with fewer than 4 notes in O, **When** analysed, **Then** it is listed as sparse and not scored.
3. **Given** a lane that is eligible in O but sparse, zero-span or missing in the candidate, **When** analysed, **Then**
   it credits 0, keeps its weight and is listed in the separate report.

---

### User Story 4 - Harmonic overlap as a labelled diagnostic (Priority: P2)

The report shows, for O and the candidate, the share of jointly sounding time per lane pair free of semitone
pitch-class clashes, labelled diagnostic and never entering any score.

**Why this priority**: Research asked for it beside the capped role; it cannot see octave masking, so it is not scored.

**Independent Test**: Moving a lane by whole octaves leaves the diagnostic unchanged; adding a semitone clash lowers it;
the v2 composite is identical with and without it.

**Acceptance Scenarios**:

1. **Given** two lanes sounding a minor second apart for half their joint time, **When** analysed, **Then** that pair's
   clash-free share is 0.5.
2. **Given** the same candidate transposed by one octave in one lane, **When** analysed, **Then** the diagnostic is
   unchanged.

---

### Edge Cases

- O has fewer than two sounding pitched lanes: v2 role is `unknown`, never a neutral value.
- O has no eligible velocity lane: v2 velocity is `unknown`; no division by zero.
- A pair with no jointly sounding time: its harmonic overlap is `unknown` and is left out of the diagnostic mean.
- A pair whose O distance is 0: its cap is 0 and it credits 0.
- Unknown v2 terms are excluded from the v2 composite and counted in its coverage, exactly as v1 handles unknown terms.
- The candidate has fewer than two pitched lanes while O has two or more: v2 role is computed with the silent lanes
  missing (credit 0), even though v1 role is unknown.
- O exceeds the input cap (262,144 bytes) or the note limit: refused, as for the candidate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analyze contract (core analysis, `studio chart analyze` and MCP `chart.analyze`) MUST accept an
  optional O input: the original chart text in the same dialect (`original`). Without it, output MUST be byte-identical
  to the current report. A non-string or empty
  `original` is refused as `chart.analysis.original`; an unreadable or oversized O is refused with the chart reader's
  error code (for example `chart.analysis.read`, `chart.analysis.limit`), and no partial report is returned.
- **FR-002**: With O, the report MUST add one `chart_v2` block and MUST leave every v1 field (metrics, composite C_W and
  all other fields) unchanged.
- **FR-003**: The `chart_v2` block MUST name the version `mg.chart.v2/1` and carry `definition_sha256`, the SHA-256 of
  the canonical v2 definition text, and that text's identity MUST be fixed by a test (frozen).
- **FR-004 (role)**: Lanes are matched between O and the candidate by dialect lane code. The pair set and equal pair
  weights come from O's sounding pitched lanes (pitched as in v1 after the profile's lane class). Each pair credits min(candidate distance, O distance) between lane median
  pitches (the v1 median). The term is the weighted mean credit divided by 24, clipped to 0..1.
- **FR-005 (role, missing and extra)**: A lane sounding in O but silent or absent in the candidate MUST be listed as
  missing; its pairs credit 0 and keep their weight. A candidate lane O does not sound MUST be listed as extra and not
  scored.
- **FR-006 (velocity)**: For each pitched lane, the band is O's P5..P95 for that lane (the v1 percentile rule). A lane is
  eligible when O has at least 4 notes in it and a nonzero span. Each eligible lane credits the length of the overlap of
  the candidate's P5..P95 with O's band, divided by 127; a candidate lane with fewer than 4 notes or no notes credits 0
  and keeps its weight (no redistribution).
  The term is the equal-weight mean over eligible lanes.
- **FR-007 (velocity, separate report)**: Lanes sparse (fewer than 4 notes) or zero-span in O or in the candidate MUST
  be listed in a separate report with their counts. Per lane the report MUST show O's band, the candidate's P5 and P95,
  the credit, the number of notes at velocity 127 and the numbers of notes below and above O's band.
- **FR-008 (composite)**: The v2 composite MUST use the same weight profile and v1 values for every other term, with
  `arrangement.role_separation` and `expression.velocity_range` replaced by the v2 terms; the other terms are the v1
  report's values after v1's unknown rules. It MUST report value, coverage,
  excluded terms and, for the two replaced terms and the composite, the v1 value, the v2 value and v2 minus v1.
- **FR-009 (diagnostic)**: The block MUST report harmonic overlap per O lane pair for O and the candidate: the share of
  jointly sounding time with no pitch-class interval of 1 or 11 between the two lanes' sounding notes. It MUST be labelled
  diagnostic and MUST NOT enter any score.
- **FR-010**: The core v2 computation MUST stay free of Qt, network and file access; the CLI reads the O file through the
  same holdout refusal and size limit as the candidate.
- **FR-011**: v2 MUST NOT be computed on the 200 private titles as part of this feature; that run follows the gate and also computes
  corpus-level agreement with v1.

### Key Entities

- **O (original)**: the chart the candidate was derived from; source of frozen pair set, pair caps, velocity bands and
  lane eligibility.
- **v2 definition**: canonical text naming the version, the formulas and frozen parameters (24-semitone scale, 127
  velocity scale, minimum 4 notes, clash interval classes {1}); its SHA-256 is the definition hash.
- **chart_v2 block**: version, definition hash, role term with pairs, missing and extra lanes, velocity term with
  per-lane rows and the separate report, harmonic overlap diagnostic, v2 composite and v1-v2 differences.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the existing chart fixtures, the report without O is byte-identical before and after this feature (the
  v1 golden holds), and the v1 fields with O equal those without O.
- **SC-002**: On a planted pair whose candidate pair distance is twice O's, the v2 role equals O's own v2 role, while v1
  role is higher.
- **SC-003**: On a planted lane widened beyond O's band, the lane credit equals O's band width over 127; a planted
  sparse lane appears in the separate report and not in the score.
- **SC-004**: The definition hash in every v2 report equals the committed value; a changed definition changes the hash
  and fails the frozen-definition test.
- **SC-005**: Transposing a candidate lane by an octave leaves the harmonic-overlap diagnostic and the v2 composite
  unchanged by the diagnostic.

## Assumptions

- Research's four conditions hold: frozen before computing, never tuned on blind answers, both versions reported with
  the version named, and agreement with v1 reported (FR-003, FR-008).
- O and the candidate are charts of the same dialect; lane identity is the dialect's fixed lane code.
- The O band has no extra margin (margin 0): the acceptable band is exactly O's P5..P95 for that lane.
- No pre-labelled intentional doubles exist in charts today, so the diagnostic has no exemption list (frozen as empty).
- Lane eligibility and analysis-only lane classes follow the same weight-profile rules as v1 (MG-3636).
