# Feature Specification: Coordination, overlap, late-song surprise and hierarchy depth descriptors (MG-2051)

**Feature Branch**: `feat/w1-metrics-research`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-2051 AC-1 and AC-2 (source CAP-0466, owner-started 2026-12-19 "run the features from research"), with
research's binding ruling `MidiGenesis-tmp/research-r/g019-rulings.md` (MG-2051 section, 2026-12-19), which supplies
the two formulas AC-1 waited for (late-song surprise and hierarchy depth, no trained neural model).

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: How is one song-level value formed from many part pairs for onset alignment and range overlap? → A: The mean over
  all qualifying pairs (ordered pairs for onset alignment, unordered for range overlap); the explanation names the pair
  count.
- Q: How is a whole-bar circular shift applied when bars have different lengths? → A: An onset at bar b with offset o
  moves to bar (b + k) mod n with the same offset, clamped to that bar's length minus one tick; n = the song's bar count
  (bar of the last note end, at least the last onset bar + 1).
- Q: Which bars are "the first 25%" and "the last 25%" of the song for late-song surprise? → A: Early = bars with index
  < ceil(n / 4); late = bars with index >= n - ceil(n / 4); an event belongs to the bar of its onset.
- Q: Which escape method blends the PPM orders? → A: Interpolated method C: P_k(x) = (c(x) + d * P_{k-1}(x)) / (t + d)
  with t = count of the context and d = distinct symbols seen after it; contexts not seen fall through to the lower order;
  order -1 is uniform 1/128.
- Q: Which ids, family and order are registered? → A: Family `coordination`, appended after `relative_register`:
  texture.onset_alignment_excess, texture.pitch_range_overlap, melody.late_song_surprise, form.hierarchy_depth.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - How tightly parts play together, beyond chance (Priority: P1)

A musician wants to know whether two parts lock together rhythmically (a bass on the kick, a comp on the lead) more than
any two parts of the same song would by accident. The catalogue reports an onset-alignment descriptor: the share of one
part's onsets that have an onset of the other part within a 32nd note, beside the same share when the second part is
rotated by whole bars (the chance reference), and the excess over that reference.

**Why this priority**: AC-1 registers it "now", with formula, units and unknown rule.

**Independent Test**: `core.coordination_onset_alignment` plants identical parts (excess > 0), parts shifted by an
offbeat eighth (excess about 0) and too-short parts (unknown).

**Acceptance Scenarios**:

1. **Given** two pitched parts with identical onsets over 8 bars that vary from bar to bar, **When** the catalogue is
   computed, **Then** `texture.onset_alignment_excess` is above 0 and its explanation shows the value, the reference and
   the number of pairs.
2. **Given** a second part whose onsets all sit an offbeat eighth away from the first part's onsets, **When** the
   catalogue is computed, **Then** the excess is within 0.05 of 0.
3. **Given** parts with fewer than 8 onsets, or a song of one bar, **When** computed, **Then** the id is unknown with the
   reason.

### User Story 2 - How much two parts share the same register (Priority: P1)

The catalogue reports a pitch-range overlap descriptor: the shared span of two pitched parts over their joint span.

**Independent Test**: `core.coordination_range_overlap` plants disjoint ranges (0), identical ranges (1), half overlap,
a joint span of 0 (1) and a song with one pitched part (unknown).

**Acceptance Scenarios**:

1. **Given** a bass at 36..48 and a lead at 60..72, **When** computed, **Then** `texture.pitch_range_overlap` is 0.
2. **Given** two parts at 60..72 and 66..78, **When** computed, **Then** the overlap is 6 / 18 = 0.3333.
3. **Given** only drums and one pitched part, **When** computed, **Then** the id is unknown ("fewer than two pitched
   parts").

### User Story 3 - Does the end of the song still surprise (Priority: P2)

The catalogue reports late-song surprise: how unexpected the lead's pitches are in the last quarter of the song, measured
by a variable-order model that learns only from the same song's earlier notes (no corpus, no neural model), beside the
first quarter's surprise and the difference. Predictability is minus the late surprise.

**Independent Test**: `core.coordination_late_surprise` plants a lead that repeats one 8-note figure all song (late
surprise lower than early), a lead whose last quarter brings new pitches (late minus early > 0) and a 20-note lead
(unknown).

**Acceptance Scenarios**:

1. **Given** a lead repeating one figure for 16 bars, **When** computed, **Then** `melody.late_song_surprise` raw (late
   bits) is lower than the early bits shown in the explanation.
2. **Given** a lead with fewer than 32 notes, **When** computed, **Then** it is unknown.

### User Story 4 - How many levels of repetition the form has (Priority: P2)

The catalogue reports hierarchy depth: at how many block sizes (1, 2, 4, 8, 16 bars) a block repeats an earlier,
non-adjacent block.

**Independent Test**: `core.coordination_hierarchy_depth` plants an AABA song (depth >= 1), a song where no block repeats
(depth 0) and a 6-bar song (unknown).

**Acceptance Scenarios**:

1. **Given** a 32-bar AABA song (8-bar sections, A identical each time), **When** computed, **Then**
   `form.hierarchy_depth` raw is at least 1.
2. **Given** a song shorter than 8 bars, **When** computed, **Then** it is unknown.

### User Story 5 - Nothing already measured moves (Priority: P1)

**Independent Test**: `core.metrics_identity_w1` (shared with MG-1485) keeps every old value byte-identical;
`cli.chart_bytes_mg3527` stays green.

### Edge Cases

- Drum parts may be part B of onset alignment, never part A; drum parts never enter pitch-range overlap.
- Onset alignment reference uses every whole-bar circular shift k = 1..n-1 of part B (n = song bars), deterministic,
  no random numbers.
- Late-song surprise on a lead with repeated notes at one onset uses the melody line rule already used by the melody
  metrics (highest note per onset).
- Hierarchy depth compares only full blocks; empty blocks never match.
- A drums-only song: onset alignment unknown ("no part pair qualifies"), overlap unknown ("fewer than two pitched
  parts"), surprise unknown (no lead line); a song with one pitched part: overlap unknown, onset alignment known only
  when that part and a drum part both have 8 onsets.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `texture.onset_alignment_excess`: for an ordered pair (A, B) of parts, value = share of A's distinct onset
  ticks with a B onset within ±w ticks, w = PPQ / 8; reference = mean of the same share over the whole-bar circular
  shifts of B by k = 1..n-1 bars; excess = value - reference. The song value is the mean over all ordered pairs with A a
  pitched part and B any other part, both with at least 8 onsets; raw = mean excess (share, -1..1), normalized =
  (raw + 1) / 2. Unknown when the song has fewer than 2 bars or no pair qualifies, or (size bound) more than 16 parts
  or 4096 bars. The explanation states the mean value,
  the mean reference and the pair count.
- **FR-002**: `texture.pitch_range_overlap`: for two pitched parts, overlap = max(0, min(maxA, maxB) - max(minA, minB)) /
  (max(maxA, maxB) - min(minA, minB)), and 1 when the joint span is 0; raw = mean over unordered pairs of pitched parts
  with notes (semitones over semitones, 0..1); normalized = raw. Unknown with fewer than two pitched parts; drum parts
  are excluded.
- **FR-003**: `melody.late_song_surprise`: lead line = the melody line the melody metrics use; each pitch event's
  information content -log2 P is computed from a variable-order model (orders 0 to 3 blended, PPM, with an order -1
  uniform floor over 128 pitches) trained online on the same song's earlier events only; late IC = mean IC of events
  starting in the last 25% of the bars, early IC = mean over the first 25%; raw = late IC in bits, normalized = raw / 7
  clamped; the explanation reports early IC, late minus early and predictability (= - late IC). Unknown with fewer than
  32 lead notes or no event in either quarter.
- **FR-004**: `form.hierarchy_depth`: for block sizes s in {1, 2, 4, 8, 16} bars, blocks are consecutive full s-bar
  windows from bar 0; a size counts when some block j matches an earlier block i < j - 1 (non-adjacent) with Jaccard of
  their (onset tick within the block, pitch) sets of pitched notes >= 0.9 (both non-empty); raw = counted sizes (0..5),
  normalized = raw / 5. Unknown with fewer than 8 bars.
- **FR-005**: `melody.late_song_surprise` and `form.hierarchy_depth` MUST be registered as "doubt" descriptors: their
  relation cells are undeclared with a doubt reason and their cards say "doubt until a relations result settles them".
- **FR-006**: All four ids are catalogue descriptors only: no CHART family, lock rule or composite weight reads them.
- **FR-007**: Every metric value registered before this feature MUST stay byte-identical on the planted fixtures, and
  `cli.chart_bytes_mg3527` MUST stay green; captures follow research ruling 253 (versioned, never rewritten in place).

### Key Entities

- **Part**: one track with notes; pitched when its role is not drums or percussion and its channel is not 10.
- **Ordered pair (A, B)**: A pitched, B any other part.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The four ids are listed by the catalogue with formula, units, unknown rule and source, and every planted
  AC-2 case (identical parts excess > 0, offbeat-shifted parts excess about 0, AABA depth >= 1) holds.
- **SC-002**: Each id reads unknown with its reason on its planted too-small input.
- **SC-003**: 0 old metric values change on the planted fixtures; `cli.chart_bytes_mg3527` passes.

## Assumptions

- Part identity is the track, as in the existing cross-track metrics (groove family).
- PPM blending is interpolated (non-exclusive) escape method C, the IDyOM short-term model's default family (Pearce 2005;
  Pearce & Wiggins 2012); research's ruling fixes orders 0-3 and online, same-song training.
- Ids are placed in the existing families' prefixes (texture, melody, form) so readers find them by category; they form
  one new registry family "coordination" appended after the literature family.
