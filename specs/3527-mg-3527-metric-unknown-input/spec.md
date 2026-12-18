# Feature Specification: metrics say "unknown" when their input is missing (MG-3527)

**Feature Branch**: `feat/mg-3527-metric-unknown`

**Created**: 2026-12-18

**Status**: Draft (specify only; the lead reviews the impact below before planning)

**Input**: Ledger MG-3527, from research item RP-713. Acceptance:
- AC-1: each metric whose input is missing reports "unknown" with the reason, never 0 or a default, with one case per
  listed metric.
- AC-2: a combined score says which metrics it left out.

Renaming the metric field "confidence" is MG-2065 AC-2 and is out of scope here.

## What this would change, and what it must not change

This section is written for the lead's review before planning. It is based on reading the analysis sources at
1fbff75a1.

**The general metric engine.** Four metrics give a normal-looking value today when their input is missing. This
feature makes each of them "unknown", with a reason:

| Metric | Today, when the input is missing | Missing input |
|--------|----------------------------------|---------------|
| harmony.dissonance_rate | 0.0, "no simultaneous pitch pairs" | no two different pitches sound together |
| melody.leap_recovery | 1.0, "no leaps larger than a major third" | the melody has no leap larger than a major third |
| rhythm.accent_alignment | 0.5, "onsets only on or only off beats" | no onsets on the beat, or none off it |
| arrangement.role_separation | 1.0, "single pitched track" | fewer than two pitched tracks with notes |

**Where numbers would move:**
1. **Weighted composite scores** from the general engine (`midigenesis analyze` and evaluate, the studio's
   evaluation panels, the MCP evaluate and metrics tools, the comparative benchmark, campaign guards). These already
   leave out unknown metrics and list them as excluded. On sparse material the four metrics above would now be left
   out instead of counted at 0, 0.5 or 1.0, so the composite changes on those songs.
2. **Diversity search** (`src/evolution/diversity_search.cpp`). A descriptor that is absent or not finite reads as
   0.5. A descriptor that is unknown reads as its stored 0.0, because unknown metrics carry the value 0. After this
   change, more descriptors would be unknown. Unless the rule is changed, they would read 0.0 where they used to read
   0.5 or 1.0, which moves grid placement and novelty, and therefore which songs the search keeps. The spec requires
   one stated rule for unknown descriptors (FR-004), so search results and their goldens change by an explicit,
   versioned rule.
3. **Silent caps** (first 256 bars, 4096 intervals or samples, 65536 beats) change no number. They add a stated
   scope to the metric's detail text, so the JSON text of those metrics changes on long songs.

**What must not move: Music's chart and MIDI scores.** The chart scorer (chart analysis, used for the chart and MIDI
scores of every Music experiment and morph) already overrides these four fallbacks. It marks them unknown under
conditions that contain the engine's new ones:
- accent_alignment and role_separation: the same conditions;
- dissonance_rate: the chart scorer's condition is wider;
- leap_recovery: computed per lane, and skipped when the lane has no leap larger than four semitones.

So the chart and MIDI composite values, their excluded lists and the known-metric sets should be unchanged. One risk
remains: the stored value and detail of an already-unknown metric could change from, for example, 0.5 to 0.0, and the
chart report prints them. FR-006 requires the chart scorer's output to stay byte-identical. If the plan finds any
case where it cannot, implementation stops and goes back to the lead (lead guard rail: any changed metric value or
composite is an explicit version change with a migration test).

## Clarifications

### Session 2026-12-18

- Q: Is the "confidence" rename part of this? → A: No. It belongs to MG-2065 AC-2, as the ledger scope says.
- Q: Which "combined scores" does AC-2 cover? → A: Every weighted composite that reads these metrics: the engine's
  profile composite (it already lists `excluded`), the chart scorer's composite, and the diversity search descriptor
  vector, which must name its unknown descriptors.
- Q: Must the chart and MIDI scorer bytes hold, including what an already-unknown metric stores? → A: Yes (lead,
  2026-12-18). Every chart scorer output stays byte-identical. That includes the stored value and detail of metrics
  it already treats as unknown, wherever it prints or reads them today. If this cannot be held, implementation stops
  and reports to the lead.
- Q: How does the diversity-search change ship? → A: As a new versioned descriptor rule with a migration test (lead,
  2026-12-18). The current rule stays as version 1, and the existing goldens stay recorded under it. Version 1 stays
  the default for existing configurations, so no golden moves. Version 2 is chosen by name and recorded in the search
  output. Making version 2 the default is a separate, later decision. (Default taken here; reversible.)
- Q: Where does the old fallback value go once a metric reports unknown? → A: The metric result keeps it as the
  stored value, flagged unknown, and its detail starts with "unknown: " and the reason. User-facing outputs
  already show an unknown metric as "unknown" or null, never its stored value, so no output presents it as a
  measurement. The stored value exists only so that version-1 descriptors and any chart-path reader give the same
  bytes as today. (Default taken here; it is what lets FR-006 hold.)
- Q: How is the composite change versioned? → A: The four metric definitions in the metric registry gain their
  "unknown when ..." rule. A migration test lists each affected composite's old and new value on the planted songs.
  Goldens that move are regenerated with that reason. (Default taken here.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A missing input reads as unknown (Priority: P1)

A person or an AI role reads a song's metrics. When a metric could not be measured, because there is one pitched
track, no leap, no simultaneous pitches, or onsets only on the beat, the metric says "unknown" and why. It does not
show a value that looks like a measurement.

**Independent Test**: One planted song per listed metric, built so that the metric's input is missing.

**Acceptance Scenarios**:

1. **Given** a song with one pitched track, **When** it is analysed, **Then** arrangement.role_separation is unknown
   with the reason "fewer than two pitched tracks with notes", and its value is not used in any composite.
2. **Given** a melody with only steps, **When** it is analysed, **Then** melody.leap_recovery is unknown with the
   reason "no leaps larger than a major third".
3. **Given** a song with no two different pitches sounding together, **When** it is analysed, **Then**
   harmony.dissonance_rate is unknown with the reason "no two different pitches sound together".
4. **Given** a song whose onsets all fall on beats, **When** it is analysed, **Then** rhythm.accent_alignment is
   unknown with the reason "onsets only on or only off beats".

### User Story 2 - A combined score says what it left out (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a planted song where two weighted metrics are unknown, **When** a composite is computed, **Then** it
   lists both ids in its `excluded` list, and the remaining weights are renormalised as today. Each metric's own
   detail carries its reason.
2. **Given** a diversity search over candidates where a descriptor is unknown, **When** descriptors are built,
   **Then** the descriptor follows the single stated rule of FR-004, and the record names it as unknown.

### User Story 3 - Silent caps are stated (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a song longer than a metric's cap, **When** it is analysed, **Then** the metric's detail states the
   measured scope, for example "first 256 of 300 bars". The value is unchanged.

### Edge Cases

- An empty song, or one with only drums, keeps today's unknown results. The reasons are unchanged.
- A metric that is unknown for one reason (too few onsets) keeps that reason; the new reasons apply only to the four
  listed cases.
- The chart scorer's own overrides stay in force (FR-006).
- When every weighted metric of a composite is unknown, the composite keeps today's rule: coverage 0, value
  "unknown", and all ids in `excluded`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The four metrics in the table MUST report unknown, with a reason naming the missing input, in exactly
  the conditions listed. No output may show a default value for them as a measurement; the stored legacy value and its
  legacy confidence are kept only for the version-1 readers in Clarifications.
- **FR-002**: Every weighted composite MUST leave unknown metrics out and list their ids in its `excluded` list, in
  the format it has today. The reason is read from the metric's own detail ("unknown: <reason>").
- **FR-003**: A metric limited by a cap MUST state the measured scope in its detail when the cap applied, as a
  suffix "(first N of M <unit>)", for example "(first 256 of 300 bars)". Its value MUST NOT change. The caps are:
  - 256 bars: rhythm.pattern_similarity;
  - 4096 intervals: interval.longest_repeat;
  - 4096 samples: arrangement.polyphony;
  - 65536 beats: texture.empty_beat_rate and texture.active_track_variance.
  The form metrics ("; analysed the first B bars of N") and the literature segment metric ("(first 256 bars only)")
  already state their scope at the 256-bar cap; their wording stays, so their details do not move.
- **FR-004**: Diversity search MUST offer a version 2 descriptor rule that handles absent and unknown descriptors one
  way, and names each unknown descriptor in the search record. Version 1 (an absent descriptor reads 0.5, an unknown
  one its stored value) MUST stay, unchanged and the default, with its goldens. The output MUST record the rule
  version, and a migration test MUST show the two versions side by side on a planted search.
- **FR-005**: Every golden or recorded value that moves MUST be regenerated with a stated reason, under an explicit
  version change of the metric catalogue, with a migration test that shows the old and new values on the planted
  songs. Golden hashes MUST NOT be edited silently.
- **FR-006**: The chart scorer's output MUST stay byte-identical on the dev fixtures and the planted songs: values,
  details, known and unknown flags, composites and excluded lists. If that is not possible, implementation stops and
  reports to the lead.
- **FR-007**: The metric field "confidence" MUST NOT be renamed here (MG-2065).
- **FR-008**: The analysis stays in the Qt-free core, offline and deterministic.

### Key Entities

- **Metric result**: id, value, confidence, unknown flag and detail (the reason when unknown, the scope when capped).
- **Composite**: score, the weights used, and the excluded metric ids with reasons.
- **Descriptor vector** (diversity search): one value per descriptor, plus the unknown ones named.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 listed metrics report unknown with a reason on their planted case, and 0 report a default.
- **SC-002**: Every composite in FR-002 lists 100% of the metrics it left out.
- **SC-003**: The chart scorer's output is byte-identical on the dev fixtures and the planted songs (0 changed
  bytes).
- **SC-004**: Every changed golden is listed with its reason and covered by the migration test.

## Assumptions

- The chart scorer's override conditions contain the engine's new conditions. This was read from the source at
  1fbff75a1. The plan proves it on planted cases before any code changes.
- Music's lane reads scores only through the chart scorer. Any other path Music uses would be found and listed in
  the plan.
- No new metric is added and no weight profile changes.

## Metric schema version (lead, 2026-12-18, analyze finding C1, option A)

- The metric catalogue moves to `mg.metrics.v2`; the four changed definitions are at registry version 2.
- tests/fixtures/metrics/baseline_v2.txt is frozen on Windows. baseline_v1.txt stays frozen and is still checked: it
  may differ from the current snapshot only by the 8 declared unknown-flag flips and the header's schema.
- Pending, recorded on their own runtimes and never derived: baseline_v2.txt for the glibc-2.39, glibc-2.43 and macOS 27
  runtime-pin sets. Until then the v2 comparison on those runtimes reports pending (ctest skipped), not passed.

## Legacy readers (lead, 2026-12-18, option a)

The chart scorer, suggest's MIDI scorer and its slices (metric localization), the chart identity check and the `analyze` CLI
(accept.py's ruling-134 known set and composite) read the four metrics as mg.metrics.v1 did: known, with the stored legacy value and the v1 detail (`computeMetricsLegacyV1`). Their
output stays byte-identical. Composites, the evaluation view, the metric card, the frozen baseline and every other reader
of `computeMetrics` see v2.

## Follow-up candidates (not in this feature)

- The export package's metrics.json prints the stored value beside `unknown: true` for every unknown metric. Printing
  null there would move export goldens beyond these four metrics. Recorded as an RP-713 follow-up candidate (lead,
  2026-12-18).
- Making diversity descriptor rule v2 the default (lead, 2026-12-18: v1 stays the default).
- Owner question (lead, 2026-12-18, option b not taken): let the chart scorer, suggest's MIDI scorer and slices, metric
  localization and the chart identity check honour the v2 unknown flag too. That would move Music-lane numbers (for
  example funk-002's role_separation slice deviations), so it needs the owner.
