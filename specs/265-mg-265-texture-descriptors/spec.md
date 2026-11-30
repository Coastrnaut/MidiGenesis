# Feature Specification: MG-265 Texture descriptors

**Feature Branch**: `worktree-agent-a44911bbfdb06deb1` (spec directory `265-mg-265-texture-descriptors`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-265 Texture descriptors: Add polyphony mean/variance, empty beat rate, sustained overlap, register occupancy, active track count variance and density arc. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Empty/monophonic/polyphonic fixtures; no assumption higher better. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker found (offline, Qt-free, no new dependency, no external data).

- Q: Does polyphony count sounding notes or distinct sounding pitches, and over which time? → A: Distinct sounding pitches of pitched notes (unisons doubled across tracks count once), weighted exactly by time over the spans where at least one pitched note sounds (silence excluded); variance is the time-weighted population variance of the same count.
- Q: What exactly is "sustained overlap"? → A: Over the distinct onset times of pitched notes: the share of onset times at which a pitched note that started strictly earlier is still sounding (start < t < end); notes starting together never count as sustained over each other.
- Q: Is a beat "empty" when nothing starts in it or when nothing sounds in it? → A: When no note of any track (drums included) sounds anywhere in it; beats run from tick 0 to the end of the last sounding note, beat = denominator note of the meter in effect, at most the first 65,536 beats.
- Q: Which shape does the density arc compare against, and what density? → A: Pearson correlation of per-bar density (note onsets of all tracks per quarter note of bar length) with the single mid-piece arch sin(pi*(i + 0.5)/B) over bars 0..B-1, B = bar of the last onset + 1; positive = peak in the middle, negative = dip in the middle. The per-bar curve is exposed for inspection.
- Q: Which styles receive advisory texture ranges? → A: The existing style names (common_practice, pop_rock, electronic) for polyphony mean, empty beat rate, sustained overlap and active track count variance; uncalibrated conventions until MG-273; values never change with style.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - How thick is the texture, and how much does it vary (Priority: P1)

A producer reviewing a generated arrangement wants to know how many pitches sound together while music is
playing, how much that number fluctuates, how many octave registers are in use at once, and whether new
notes enter over held notes (pad under a melody) or move together in blocks.

**Why this priority**: The only existing texture measure (`arrangement.polyphony`) samples the grid on beats
only and averages silence in, so off-beat or staccato material is invisible to it and a piece with long
rests reads as thin even when its playing passages are dense.

**Independent Test**: A monophonic line reports one pitch at a time with zero variance and one register; a
held three-note pad under a four-note melody followed by a solo note reports the hand-computed time-weighted
mean 3.4 pitches, variance 1.44, register occupancy 1.8 and sustained overlap 3/5.

**Acceptance Scenarios**:

1. **Given** an empty composition, **When** texture descriptors are computed, **Then** all seven are unknown (never zero).
2. **Given** a monophonic melody of eight quarter notes, **Then** polyphony mean = 1, polyphony variance = 0, register occupancy = 1 and sustained overlap = 0.
3. **Given** the pad-plus-melody polyphonic fixture, **Then** polyphony mean = 3.4, variance = 1.44, register occupancy = 1.8 and sustained overlap = 0.6 exactly.
4. **Given** block chords that start and stop together, **Then** sustained overlap = 0 while polyphony mean = 3 (the two descriptors measure different things).

---

### User Story 2 - Silence, layering and the density shape over time (Priority: P1)

A reviewer wants to know how much of the timeline is silent, whether instruments enter and leave (layering)
or play throughout, and whether note density rises to a peak in the middle of the piece or dips there.

**Why this priority**: Build-ups, breakdowns and rests are core arrangement decisions; existing metrics only
compare planned section energy with density or measure the spread of section densities, not their order.

**Independent Test**: In the polyphonic fixture 4 of 9 beats are empty, the per-beat active track count
(2, 2, 2, 2, 0, 0, 0, 0, 1) has variance 8/9, and density per bar (1.75, 0, 0.25 onsets per quarter note)
correlates with the mid-piece arch by a hand-computed negative coefficient.

**Acceptance Scenarios**:

1. **Given** the polyphonic fixture, **Then** empty beat rate = 4/9 and active track count variance = 8/9.
2. **Given** a density profile rising to a mid-piece peak and the same bars in valley order (4, 2, 1, 1, 2 notes), **Then** density arc is positive for the first and negative for the second while the multiset of bar densities is identical.
3. **Given** a monophonic melody with every beat sounding, **Then** empty beat rate = 0 and active track count variance = 0.

---

### User Story 3 - No assumption that higher is better (Priority: P1)

A user must never read a texture descriptor as a score. Thick and thin textures, silence and layering are
stylistic choices.

**Acceptance Scenarios**:

1. **Given** every texture descriptor, **Then** it is registered as a neutral descriptor (not conformance) and its "higher means" text states a property, never a judgement.
2. **Given** the same normalized value, **When** interpreted for two different declared styles, **Then** at least one texture descriptor falls inside one style's advisory range and outside another's; the value itself is identical for every style.

---

### User Story 4 - Non-redundancy with the frozen baseline (Priority: P2)

A metric maintainer needs evidence that each new descriptor measures something the existing 79 metrics do not.

**Acceptance Scenarios**:

1. **Given** off-beat staccato notes, **Then** the baseline beat-sampled polyphony is 0 while polyphony mean is 1.
2. **Given** a monophonic line sweeping three octaves, **Then** pitch range is 36 semitones while register occupancy is 1.
3. **Given** two tracks with equal note counts that enter one after the other versus play throughout, **Then** the baseline density balance is equal while active track count variance differs.
4. **Given** the same bar densities in arch and valley order with one section per bar, **Then** the baseline section contrast is equal while density arc has opposite sign.

### Edge Cases

- Silence between notes is excluded from the polyphony and register statistics (they describe the texture while something sounds) but counted by the empty beat rate.
- Drum and percussion tracks have no meaningful pitch: excluded from polyphony, register and sustained overlap; included in empty beats, active tracks and density (they are part of the texture in time).
- Notes of zero duration never sound: ignored by every texture descriptor. Pitched notes outside MIDI 0..127 are ignored by the pitch-based descriptors (analysis U1).
- Unisons doubled across tracks count as one sounding pitch.
- Meter changes: beats follow the meter map (beat = denominator note value); density per bar is normalized by bar length in quarter notes.
- Very long material: beat-based descriptors consider at most the first 65,536 beats (documented cap).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Add seven descriptors: polyphony mean, polyphony variance, empty beat rate, sustained overlap, register occupancy, active track count variance and density arc, appended to the versioned metric registry after the existing families.
- **FR-002**: Each descriptor is registered with formula, units, direction (a property, never "better"), advisory range, scope, confidence rule, unknown condition, overlap declaration and reference fixtures; each value carries raw value in physical units, normalized value 0..1, confidence, unknown flag and explanation.
- **FR-003**: Every texture descriptor is of kind "descriptor".
- **FR-004**: Unknown (never zero): all seven when there are no notes; polyphony, register and sustained-overlap descriptors when there are no pitched notes; sustained overlap with fewer than two pitched onset times; active track variance with fewer than two beats; density arc with fewer than three bars or no density variation.
- **FR-005**: A per-bar density curve is available to callers so the arc can be inspected, not only summarized.
- **FR-006**: Style-aware interpretation is extended with advisory ranges for polyphony mean, empty beat rate, sustained overlap and active track count variance under the existing styles common_practice, pop_rock and electronic; styles change interpretation only, never values.
- **FR-009**: Exact semantics per Clarifications: polyphony and register statistics over distinct sounding pitches weighted by time while at least one pitched note sounds; sustained overlap over distinct pitched onset times; empty beats are beats in which nothing sounds; density arc against sin(pi*(i + 0.5)/B).
- **FR-007**: Non-redundancy with `arrangement.polyphony`, `pitch.range_semitones`, `arrangement.density_balance` and `arrangement.section_contrast` is documented with fixtures where they disagree.
- **FR-008**: The independent oracle recomputes all seven on the seven reference fixtures with 0 mismatches; the 39 frozen baseline values remain byte-identical and the round-1 benchmark gate passes.

### Key Entities

- **Sounding segment**: a time span in which the set of sounding pitched pitches is constant (count of pitches, count of octave bands).
- **Beat**: a span of one denominator note from the meter map, from the start to the end of the last sounding note.
- **Density curve**: onsets per quarter note for each bar from the first bar to the bar of the last onset.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Empty, monophonic and polyphonic fixtures reproduce the hand-computed values within 1e-12 (1e-9 for correlations).
- **SC-002**: 100% of texture descriptors are neutral descriptors; at least one descriptor is interpreted differently by two styles for the same value.
- **SC-003**: 100% of the documented unknown cases are reported unknown; the oracle reports 0 mismatches over the 7 reference fixtures.
- **SC-004**: The frozen baseline shows 0 differences; the registry grows from 79 to 86 metrics.
- **SC-005**: Computing all texture descriptors for the longest reference fixture adds well under one second.

## Assumptions

- Normalizations: polyphony mean (raw - 1) / 7, register occupancy (raw - 1) / 4, both variances raw / 4, shares as is, correlation (r + 1) / 2; all clamped to 0..1. Advisory ranges are uncalibrated (calibration is MG-273) and never quality judgements.
- Octave band = MIDI pitch div 12 (C to B); a voicing straddling B/C counts two bands (documented limitation).
- Non-goals: no perceptual voice-count claim (Huron 1989 voice denumerability is a perceptual result we do not measure), no audio or timbre analysis, no orchestration critique, no generation changes.
- Read-only analysis: the family never mutates a composition, so track/chord/note locks and approvals are unaffected; offline, no networking, no new dependency (analysis G1).
- Depends on MG-264 (registry at 79 metrics) and the existing style-target table (MG-261).
