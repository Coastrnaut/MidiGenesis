# Feature Specification: MG-2997 Metric details: inputs, blocks, signed values and sampled coverage

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2997-mg-2997-cap-evaluation-metrics-metric-details-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2997: metric details: list contributing tracks, roles and chord sources (CX012-0041); show repeated blocks per track and flag when the cap is reached (CX012-0207); show a signed value with the selected track and span (CX012-0203); report the coverage of sampled time for a statistic (CX012-0177); planted runs must be rejected."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: How is the details view asked for? → A: A new studio command `metrics details <metric-id> [--track NAME]` beside `metrics card`, reading the song like `analyze`; output schema `mg.metric.details/1`. `analyze` itself is unchanged.
- Q: What is a track's role? → A: The role stored on the track in the song (lead, bass, chords, drums, other and so on); a track named in the song keeps its name, an unnamed one is "Track N".
- Q: What is a repeated block, and when does a track sound in a statement? → A: A block is one maximal run the metric counts (first statement start bar, repeat start bar, length R, lag k); a track sounds in a statement when at least one of its notes starts in those bars.
- Q: What is the span of an alignment pair? → A: Bars 1 to n, n = bars to the last note end, as the metric uses; per pair the value is the pair's excess, signed.
### Session 2026-12-24 (group builder, reversible lead decision)

- Q: Where are the per-family detail functions declared, given that `metric_families.h` is on the frozen seam list
  (tests/r6/seams/seam_contract_frozen.cmake)? → A: in the internal header `src/analysis/metric_details_parts.h`;
  `metric_families.h` is unchanged. The parity guard compares against `detail::computeFamilyMetrics` (the same values as
  `computeExtendedMetrics`, without the audio render); the test checker still compares against `computeAllMetrics`.


## User Scenarios & Testing *(mandatory)*

A metric value today comes with one explanation line. A producer who wants to know what a value rests on (which parts,
which chords, which repeated blocks, which part pair, how much of the song was sampled) cannot see it. Each of the four
review asks names one metric family; this feature adds a read-only details view for one metric per ask, whose value is
always the metric's own value.

### User Story 1 - Which tracks, roles and chords a harmony value rests on (Priority: P1)

For `harmony.chord_tone_duration` the details list every track that contributed overlap time (name, role, overlap
time, chord-tone share) and the chord source: the song's chord events (count, first and last symbol, span), or "none".

**Why this priority**: AC-1.

**Independent Test**: a song with piano, bass and drums and eight chord events lists piano and bass (drums have no
pitch), their roles, and "song chord events: 8".

**Acceptance Scenarios**:

1. **Given** a song with chord events, **Then** the contributing tracks, their roles and the chord source are listed and the value equals the metric's value.
2. **Given** no chord events, **Then** the chord source is "none" and the value is unknown as the metric reports.

---

### User Story 2 - Repeated blocks and the cap (Priority: P2)

For `form.repeated_block_coverage` the details list each repeated block (first statement bars, repeat bars, length),
and per track whether the track sounds in both statements; when the song is longer than the 256-bar form cap the
details say "cap reached: only bars 1-256 were compared".

**Why this priority**: AC-2.

**Independent Test**: an AABA song with 8-bar sections lists the runs the metric counts (A at bars 1-8 against 9-16, 1-8 against 25-32, 9-16 against 25-32), with the tracks sounding in each statement, and covered bars / bars equal to the metric's raw value; a 300-bar song reports cap reached with bars 1-256 compared.

**Acceptance Scenarios**:

1. **Given** repeated blocks, **Then** each is listed with its tracks, and covered bars / bars equals the metric's raw value.
2. **Given** a song over the cap, **Then** cap reached is true with the compared range.

---

### User Story 3 - A signed value with its track and span (Priority: P2)

For `texture.onset_alignment_excess` (a signed value, -1..1) the details show the signed excess per part pair; with a
selected track, only the pairs where it leads, their mean and the bar span compared.

**Why this priority**: AC-3.

**Independent Test**: a song where the bass starts with the kick shows a positive excess for the pair (Bass, Drums) with span bars 1-16; a pad that avoids the drums shows a negative one.

**Acceptance Scenarios**:

1. **Given** `--track Bass`, **Then** only Bass-led pairs are shown, each with its sign and the span.
2. **Given** an unknown track name, **Then** the request is refused with the known names.

---

### User Story 4 - How much time a statistic sampled (Priority: P3)

For `groove.complementary_coverage`, a grid statistic, the details report the sampled span (bars and slots from the
first bar to the last onset bar), the song's full span, and their share ("sampled 30 of 32 bars, 93.8%").

**Why this priority**: AC-4.

**Independent Test**: a 32-bar song whose last onset is in bar 30 reports 30 of 32 bars sampled.

**Acceptance Scenarios**:

1. **Given** any song, **Then** sampled and full spans and the share are reported with the value.
2. **Given** a planted details result whose value differs from the metric's value, or which omits a required field, **Then** the test rejects it.

### Edge Cases

- A metric id outside the four supported ids: refused, listing the supported ids.
- A song where the metric is unknown: details give the metric's own unknown reason, no invented numbers.
- A track name given for a metric other than `texture.onset_alignment_excess`: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A details view MUST exist for `harmony.chord_tone_duration`, `form.repeated_block_coverage`, `texture.onset_alignment_excess` and `groove.complementary_coverage`.
- **FR-002**: Every details result MUST carry the metric id, raw value and normalized value equal to the registry's computed values for the same song.
- **FR-003**: Harmony details MUST list contributing tracks (name, role, overlap time, chord-tone share) and the chord source.
- **FR-004**: Form details MUST list repeated blocks with the tracks sounding in each statement and a cap-reached flag with the compared range.
- **FR-005**: Alignment details MUST list signed per-pair values with the span; a selected track filters to the pairs it leads and gives their mean.
- **FR-006**: Grid details MUST report sampled span, full span and coverage share.
- **FR-007**: No metric value, registry row, CHART input, analyze output or stored song changes; read-only, offline.

### Key Entities

- **Details result**: metric id, raw, value, unknown reason, family-specific section.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the four metrics, the fixture details match the expected lists and the value equals the metric's value (backlog.mg_2997.ac01_contributing_tracks, ac02_repeated_blocks_cap, ac03_signed_track_span, ac04_sampled_coverage).
- **SC-002**: Planted results (value changed, a contributing track dropped, cap flag cleared on a 300-bar song, sign flipped, coverage share wrong) are rejected (backlog.mg_2997.ac01_planted).
- **SC-003**: Details for a 200-bar, 16-track song take under 1 second per metric.

## Assumptions

- One metric per ask covers the ask; more metrics can get details later with their own ids.
- The song records chord events but not where they came from; the chord source names the song's chord events and does not guess an origin.

## Notes

- **GUI split (studio window slot)**: a details panel in the studio's metric view is a separate split.
