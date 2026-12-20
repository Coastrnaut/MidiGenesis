# Feature Specification: Versioned voice-pair, closing-tonic and all-lead metrics, and weighted chromaticism (MG-2063)

**Feature Branch**: `feat/w1-metrics-research`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-2063 AC-2..AC-5 (source CAP-0472, owner-started 2026-12-19 "run the features from research"), with
research's binding ruling `MidiGenesis-tmp/research-r/g019-rulings.md` (MG-2063 section, 2026-12-19): the fixes are
right but their values move the lock, so they are implemented under new versioned ids (suffix `_v2`); existing ids and
their fixture and capture hashes stay byte-identical; the CHART keeps reading the old ids until a later re-lock; AC-5
is additive.

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: How is the confidence of a `melody.*_v2` value combined across leads? → A: The interval-count weighted mean of the
  per-lead confidences, over the leads where the metric is known; the explanation names the number of leads scored.
- Q: When is a `melody.*_v2` value unknown? → A: When at least two leads qualify but the metric is unknown on every one
  of them; the reason is the first lead's reason. With fewer than two qualifying leads the old id's value, confidence,
  unknown flag and explanation are copied (explanation prefixed "single lead:").
- Q: Does `voice.parallel_perfect_rate_v2` count a part that holds a note (no new onset) as moving? → A: No: a part
  moves when its highest sounding pitch differs between the two onsets; a held or repeated pitch does not move.
- Q: Which onsets bound the voice transitions? → A: Consecutive distinct onset ticks of pitched notes with duration > 0
  over all pitched parts, as the old id's sonority stream.
- Q: Which ids, family and order are registered? → A: Family `versioned`, appended after `coordination`:
  voice.parallel_perfect_rate_v2, harmony.cadence_strength_v2, longform.final_resolution_v2, the eight melody.*_v2 in
  baseline order, harmony.chromaticism_weighted; each _v2 has version 2.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Voice pairs follow the parts, not their register order (Priority: P1)

`voice.parallel_perfect_rate` pairs voices by register rank (lowest with lowest). When two parts cross, the pairing
swaps and the metric compares a part with the other part's previous note. The musician asks for a version that pairs each
part with itself.

**Independent Test**: `analysis.voice_pairs_tracks` plants two tracks that cross in contrary motion (part A 60 to 69,
part B 67 to 62): ranked by register the low and high voices both rise a step and keep a fifth, a phantom parallel;
`voice.parallel_perfect_rate_v2` reads 0 (the parts move in contrary motion) while `voice.parallel_perfect_rate` keeps
its old, rank-paired value 1.

**Acceptance Scenarios**:

1. **Given** two single-line tracks that cross in contrary motion while their register-ranked voices form parallel
   fifths, **When** the catalogue is computed, **Then** `voice.parallel_perfect_rate_v2` reads 0 while the old id reads
   1 (its rank-paired value, unchanged).
2. **Given** two tracks moving in parallel fifths without crossing, **When** computed, **Then** both ids read 1.
3. **Given** a song with one pitched track, **When** computed, **Then** the v2 id is unknown ("no transition with two
   parts that both move").

### User Story 2 - A section ending on its own tonic counts as closed (Priority: P1)

`harmony.cadence_strength` and `longform.final_resolution` compare the closing chord with the song's first key. A
bridge in A minor (after a key change) ending on A scores 0 against a C major song key.

**Independent Test**: `analysis.closing_tonic_section` plants a C major song with a key change to A minor for its last
section, whose last chord is A minor: `harmony.cadence_strength_v2` counts that section as ending on its tonic, and
`longform.final_resolution_v2` reads 1; the old ids keep their old values.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** computed, **Then** the bridge section scores 1 under the v2 cadence id and
   `longform.final_resolution_v2` reads 1.
2. **Given** a song with no key changes, **When** computed, **Then** the v2 ids equal the old ids.

### User Story 3 - Every lead track is scored (Priority: P1)

The melody metrics read one melody line: the highest note at each onset over all lead tracks merged. A second lead that
plays under the first, or alternates with it, is hidden or spliced into the first one's intervals.

**Independent Test**: `analysis.all_lead_tracks` plants two lead tracks with different behaviour (one stepwise, one
leaping, the leaping one always lower): the `melody.*_v2` ids are the note-weighted means over both leads, so
`melody.stepwise_ratio_v2` lies strictly between the two leads' own values; the old ids keep their old values.

**Acceptance Scenarios**:

1. **Given** the planted two-lead song, **When** computed, **Then** every `melody.*_v2` id equals the weighted mean of
   that metric computed on each lead alone (weights: interval counts).
2. **Given** a song with at most one lead track, **When** computed, **Then** each `melody.*_v2` id equals the old id.

### User Story 4 - Chromaticism weighted by how long the notes sound (Priority: P2)

`harmony.chromaticism` counts distinct non-scale pitch classes, so one passing sixteenth counts as much as a whole bar of
borrowed colour. A duration-weighted value is shown beside the count.

**Independent Test**: `analysis.chromaticism_weighted` plants two songs with the same single non-scale pitch class,
once as a sixteenth and once as half the song: the count is equal (1), `harmony.chromaticism_weighted` is larger for
the second and its explanation shows the count beside it.

**Acceptance Scenarios**:

1. **Given** a song whose non-scale pitch class sounds for at least 1/12 of the note time, **When** computed, **Then**
   that class counts fully (1) in `harmony.chromaticism_weighted` raw.
2. **Given** no pitched notes, **When** computed, **Then** the id is unknown.

### User Story 5 - Nothing already measured moves (Priority: P1)

**Independent Test**: `core.metrics_identity_w1` keeps every old value byte-identical; `cli.chart_bytes_mg3527` stays
green.

### Edge Cases

- Key in force at a bar = the latest key change at or before that bar, else the song key.
- A part with chords: its sounding pitch at an onset is its highest sounding pitch (its own top line).
- Leads with fewer than five notes are skipped by the v2 melody aggregation; when none remain the v2 id reads as the old
  id would on the song's melody line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `voice.parallel_perfect_rate_v2`: parts = pitched tracks with notes; at every distinct pitched onset each
  sounding part contributes its highest sounding pitch; for consecutive onsets, every pair of parts sounding at both and
  both moving is counted; parallel when they move in the same direction and their interval mod 12 is 0 or 7 at both
  onsets; raw = parallel / counted. Unknown when no pair is counted.
- **FR-002**: `harmony.cadence_strength_v2`: as `harmony.cadence_strength`, except the tonic of each section is the
  tonic of the key in force at the section's last bar.
- **FR-003**: `longform.final_resolution_v2`: 1 when the last chord's root is the tonic of the key in force at that
  chord's bar, else 0.
- **FR-004**: `melody.<m>_v2` for the eight baseline melody metrics (stepwise_ratio, leap_recovery, motif_recurrence,
  contour_variety, range_usage, pitch_entropy, interval_entropy, phrase_development): each lead track (pitched, role
  Lead, at least five notes) is scored alone with the old formula; the v2 value is the mean weighted by each lead's
  interval count, over leads where the metric is known. With fewer than two such leads the v2 value equals the old id.
- **FR-005**: `harmony.chromaticism_weighted`: non-scale = outside the scale of the song key, exactly as
  `harmony.chromaticism` decides it; time = summed duration of pitched (non-drum) notes; raw = sum over non-scale pitch
  classes of min(1, 12 x time on that class / total pitched note time); normalized = raw / 5 clamped to 0..1; the explanation shows the distinct count beside it.
  Unknown with no pitched notes.
- **FR-006**: The old ids (`voice.parallel_perfect_rate`, `harmony.cadence_strength`, `longform.final_resolution`,
  the eight `melody.*`, `harmony.chromaticism`) keep their formulas and values byte-identical; the CHART, lock
  statistics, composite weights and chart2/lock keep reading them; no new id enters a CHART family or weight profile.
- **FR-007**: Every metric value registered before this feature stays byte-identical on the planted fixtures, and
  `cli.chart_bytes_mg3527` stays green; captures follow research ruling 253.

### Key Entities

- **Versioned id**: a new registry id `<old id>_v2` with version 2 and a formula that names what changed from the old
  id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The four AC tests pass on their planted inputs and fail on the old ids where the ledger says they fail
  (pairs swap, scores 0 against the song key, only the merged line, only the count).
- **SC-002**: 12 new ids are listed by the catalogue; 0 old values change on the planted fixtures.
- **SC-003**: `cli.chart_bytes_mg3527` passes.

## Assumptions

- Ruling: the identity run on the v1 165 corpus is research's/integration's read-only check; this branch proves identity
  on the repository fixtures, which is sufficient by construction because no old code path is edited.
- "Section key" is the key in force at the section's last bar (the score carries keys only as key changes).
