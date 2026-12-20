# Feature Specification: Accent alignment with the bar's real beat grouping (MG-2074)

**Feature Branch**: `feat/w1-metrics-research`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-2074 AC-7 (source CAP-0477 part 4, owner-started 2026-12-19 "run the features from research"): the accent
metric uses the bar's real beat grouping (for example 3+3+2 in 8/8) to decide which positions are strong. Research's
binding ruling `MidiGenesis-tmp/research-r/g019-rulings.md` (MG-2074 section): a new id `rhythm.accent_alignment_v2`;
the old id is unchanged because v1 and the range CHART read it; an in-place change would need a zero-change identity
run on the v1 400, the fold-0 section 9 sample and the lock corpus, and the versioned id is the expected route.

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: What is the confidence of `rhythm.accent_alignment_v2`? → A: The same rule as the old id (onset count based), so
  the two are comparable.
- Q: Is "on the group start" exact or within a tolerance? → A: Exact tick equality with the group start inside the bar,
  as the old id's exact `tickInBar % beat == 0` test.
- Q: How are group starts computed in ticks? → A: unit = ticksPerBar / numerator (the denominator note); group starts are
  the running sums of the group lengths times unit, starting at 0.
- Q: Is the grouping declaration a CHART input or a new MGL construct? → A: Neither: it is song metadata read only by
  this id; MGL and the CHART are unchanged.
- Q: Where is the id registered? → A: In the `versioned` family after the MG-2063 ids, version 2.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Strong positions follow the grouping (Priority: P1)

A musician writes an 8/8 groove felt as 3+3+2 and accents the group starts (eighths 1, 4 and 7). The current accent
metric treats every quarter-note beat (eighths 1, 3, 5, 7) as strong, so accents on eighth 4 count as off-beat accents
and the value says the accents fight the metre. The musician wants a version that knows the grouping.

**Why this priority**: it is the whole of AC-7.

**Independent Test**: `backlog.cap_0477d.ac01_accent_metric_real_bar_grouping` plants an 8/8 song declared 3+3+2
whose accents fall on eighths 1, 4 and 7: the test checks that the strong positions are exactly 1, 4 and 7, that
`rhythm.accent_alignment_v2` reads above 0.5 (accents on strong positions), and that `rhythm.accent_alignment` keeps its
old value (which counts eighth 4 as off-beat).

**Acceptance Scenarios**:

1. **Given** an 8/8 bar with grouping 3+3+2, **When** strong positions are listed, **Then** they are eighths 1, 4 and 7
   (ticks 0, 3 x PPQ/2, 6 x PPQ/2).
2. **Given** the planted 3+3+2 song with louder notes on 1, 4 and 7, **When** the catalogue is computed, **Then**
   `rhythm.accent_alignment_v2` > 0.5 and its explanation names the grouping used.
3. **Given** the same song under the old id, **When** computed, **Then** `rhythm.accent_alignment` is byte-identical
   to its value before this feature.
4. **Given** a 4/4 song with no declared grouping, **When** computed, **Then** the v2 value equals the old value (one
   group per beat).

### User Story 2 - Nothing already measured moves (Priority: P1)

**Independent Test**: `core.metrics_identity_w1` keeps every old value byte-identical; `cli.chart_bytes_mg3527` stays
green.

### Edge Cases

- Grouping source: the song's metadata `analysis.grouping` (for example "3+3+2", in units of the metre's denominator)
  applies to every bar whose numerator equals the sum of the groups; a malformed value is ignored (never an error).
- Default grouping when none is declared or it does not fit the bar: x/8 with x divisible by 3 groups in threes
  (6/8 = 3+3, 9/8, 12/8); other x/8 groups in twos with a final three when x is odd (5/8 = 2+3, 7/8 = 2+2+3); every
  other metre has one group per beat (denominator note). x/8 bars with x below 4 (1/8, 2/8, 3/8) are one group.
- Each bar uses its own metre from the meter map (the old id uses the first bar's beat for every bar).
- Onsets only on strong or only on weak positions: unknown with the reason, as the old id under mg.metrics.v2.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `rhythm.accent_alignment_v2`: onsets of all notes (drums included, as the old id); an onset is strong
  when its position in its bar is the start of a group of that bar's grouping; raw = 0.5 + (mean strong velocity - mean
  weak velocity) / 64, clamped to 0..1; normalized = raw; unknown when there are fewer than four onsets or no onset on
  one of the two sides.
- **FR-002**: The grouping of a bar MUST be the declared `analysis.grouping` when it parses as positive integers joined
  by "+" whose sum equals the bar's numerator, else the default grouping of the Edge Cases.
- **FR-003**: `rhythm.accent_alignment` MUST stay byte-identical (formula, value, relation row, card); v1, the range
  CHART, lock statistics and weight profiles keep reading it; the v2 id joins no CHART family or weight profile.
- **FR-004**: Every metric value registered before this feature stays byte-identical on the planted fixtures, and
  `cli.chart_bytes_mg3527` stays green; captures follow research ruling 253.

### Key Entities

- **Beat grouping**: ordered group lengths in denominator units whose sum is the bar's numerator; strong positions are
  the group starts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted 3+3+2 case lists strong positions {1, 4, 7} and the v2 value exceeds 0.5 while the old value
  is unchanged.
- **SC-002**: On a 4/4 song without a declared grouping the v2 and old values are equal.
- **SC-003**: 0 old metric values change on the planted fixtures; `cli.chart_bytes_mg3527` passes.

## Assumptions

- The score carries no grouping of its own; the song metadata key `analysis.grouping` is the declaration, read like
  `analysis.swing`. The in-place route of the ruling is not taken (no corpus identity run is available in this branch),
  so the versioned id is used, as the ruling expects.
