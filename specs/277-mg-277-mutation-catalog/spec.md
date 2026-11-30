# Feature Specification: MG-277 Mutation catalog

**Feature Branch**: `worktree-agent-aa0a7f043a17cf4b0` (spec directory `277-mg-277-mutation-catalog`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-277 Mutation catalog: Expand to at least 50 meaningful musical mutation operations across motif, rhythm, harmony, arrangement and expression. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Each mutation has invariant, seed and lock tests. Use existing MidiGenesis code and preserve historical gates."

## Context

Count before this feature (verified in source, 2026-11-30): **6** mutation operators, the round-1 MG-089 set
`phrase, rhythm, chord, octave, arrangement, instrumentation`. They stay unchanged (same behaviour, same
random draws), so every existing evolution result and fixture is preserved. This feature adds a separate,
versioned catalog of named operators; the round-1 set is not counted towards the new catalog.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (offline, Qt-free, additive).

- Q: How is the region defined and when is a target invalid? → A: bars = 0 means the whole piece [tick 0, start of bar P) with P = max(1, the composition's bar count) and requires s = 0; otherwise [start of bar s, start of bar s + bars). Track index outside the track list (other than -1 = automatic), s < 0, bars < 0, bars = 0 with s != 0, or s + bars > P give `mutation.bad_target`. Region membership is decided by note onset (chord start) only.
- Q: How is the track chosen when none is given, and in which order are errors reported? → A: Harmony operators ignore the track. Otherwise the candidate tracks are those with at least one note starting in the region (pitched tracks only for operators that read or write pitch or programs; drums and percussion are unpitched); a track is eligible when it has editable notes (or, for program/controller operators, is unlocked). The seed picks uniformly among eligible tracks. Error order: unknown_op, bad_target, no_material (no candidate material), locked (candidate material exists but none is editable), then the operator's own precondition (not_applicable, out_of_range, size_limit).
- Q: How is "one note", "one chord" or "one pair" chosen? → A: uniformly by seed among the E notes (chords, pairs) that satisfy the operator's precondition, so a single-item operator never fails when some item qualifies.
- Q: What does a section lock protect? → A: every note and chord whose onset lies inside a locked section, on every track; no note may be added or moved with an onset inside it; region-wide controller operators skip locked-section bars; a program change (which affects every note of the track) is refused with `mutation.locked` when the track has a locked note or any section is locked. Note operators need at least one editable note on the target track.
- Q: What is the allowed pitch range? → A: [min(role default low, lowest E pitch), max(role default high, highest E pitch)] clamped to 0..127: operators never widen the existing span beyond the role's range, and pre-existing out-of-range material does not block an operator.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Apply a named, explained musical mutation (Priority: P1)

A producer (or a search procedure acting for them) picks one named mutation, for example "retrograde the
melody in bars 5-8" or "add a seventh to one chord", applies it to a chosen track and bar region of a
composition and gets back exactly what changed (note identities, chords, parameters drawn) and a one-line
description. The same composition, operator, target and seed always give the same result.

**Why this priority**: Evolution, local refinement and critic-guided edits need many small, meaningful and
explainable moves; six coarse operators cannot express "invert this motif" or "accent the downbeats".

**Independent Test**: apply every catalog operator to a fixed reference composition with a fixed seed twice:
both results are identical, the result passes score validation, and the operator's declared postcondition
holds.

**Acceptance Scenarios**:

1. **Given** the reference composition, **When** any catalog operator is applied with seed s twice, **Then** both results are identical and the reported changes are identical.
2. **Given** an operator and a target, **When** it succeeds, **Then** its exact postcondition (below) holds: only the declared properties of the declared material changed, everything else is identical.
3. **Given** the catalog, **Then** it lists at least 50 distinct operators, each with id, family, version, description, what it changes and what it preserves.

---

### User Story 2 - Locked material is never changed (Priority: P1)

A user who locked a track, a section, a chord or individual notes must be able to run any mutation without
the locked material changing. When only locked material would be affected, the mutation is refused with a
typed error and the composition is left exactly as it was.

**Why this priority**: Locks are a constitutional guarantee (Principle IV) across all engines.

**Independent Test**: for every operator, lock everything it could touch and expect a `mutation.locked`
error with the composition unchanged; then lock part of the material and verify after a successful
mutation that every locked note, chord, locked track and the content of locked sections is identical.

**Acceptance Scenarios**:

1. **Given** a target track that is locked, **When** a track operator is applied to it, **Then** `mutation.locked` and the composition is unchanged.
2. **Given** some notes and one chord locked, **When** any operator succeeds, **Then** the locked notes keep identity, pitch, timing, velocity and articulation, and the locked chord is unchanged.
3. **Given** a locked section, **When** any operator succeeds, **Then** no note or chord starting inside it is changed, removed or added.

---

### User Story 3 - Impossible requests fail with typed errors (Priority: P2)

A caller (UI, search, MGL tool) asks for an operator that cannot apply: unknown id, track out of range, a
region outside the piece, no material, a precondition not met (for example retrograde of a single note) or a
result that would leave the instrument range or exceed the size bound. Each case returns a typed error, never
a crash and never a partial change.

**Acceptance Scenarios**:

1. **Given** an unknown id, **Then** `mutation.unknown_op`.
2. **Given** a track index out of range or a region outside the piece, **Then** `mutation.bad_target`.
3. **Given** a region without eligible material, **Then** `mutation.no_material`; a precondition not met gives `mutation.not_applicable`; a pitch result outside the range gives `mutation.out_of_range`; growth beyond the size bound gives `mutation.size_limit`.
4. **Given** any error, **Then** the composition is byte-identical to the input.

---

### User Story 4 - Catalog inspection (Priority: P3)

A developer or reviewer lists the catalog by family to see coverage of motif, rhythm, harmony, arrangement
and expression and the declared postconditions, without reading code.

**Acceptance Scenarios**:

1. **Given** the catalog, **Then** every family has at least 5 operators and every id is unique.

### Edge Cases

- Empty composition, track without notes, drum track for a pitch operator: `mutation.no_material`.
- Composition without chords for harmony operators: `mutation.no_material`.
- Region containing only locked notes: `mutation.locked`.
- Every melodic pitch already in scale for "snap to scale": `mutation.not_applicable`.
- Octave or transposition leaving the track's instrument range in both directions: `mutation.out_of_range`.
- Doubling operators on a track near the size bound: `mutation.size_limit`.
- Notes overlapping the region end: only onsets decide region membership; durations are clipped where a postcondition says so.
- Automatic track choice (no track given): deterministic choice among tracks with eligible material.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide a catalog of at least 50 distinct mutation operators in five families (motif, rhythm, harmony, arrangement, expression), each with a unique stable id `family.name`, version, description, a "changes" statement and a "preserves" statement.
- **FR-002**: Applying an operator MUST take a composition, an operator id, a target (track index or automatic, start bar and bar count or whole piece) and a seeded random stream, and MUST return either a report (operator id, description, changed / added / removed note identities, changed chord indices, drawn parameter) or a typed error.
- **FR-003**: Results MUST be deterministic: identical input, operator, target and seed give an identical composition and report.
- **FR-004**: Editable notes are the notes of the target track whose onset lies in the region, that are not locked and not inside a locked section, on a track that is not locked. Editable chords are unlocked chords whose start lies in the region and not inside a locked section. Operators MUST change only editable material (and, where declared, the target track's program or controller events inside the region); everything else MUST stay identical, including note identities of kept notes.
- **FR-005**: New notes MUST receive fresh unique identities and MUST NOT start inside a locked section.
- **FR-006**: Errors MUST be typed (`mutation.unknown_op`, `mutation.bad_target`, `mutation.no_material`, `mutation.locked`, `mutation.not_applicable`, `mutation.out_of_range`, `mutation.size_limit`) and leave the composition unchanged; a successful result MUST pass score validation without errors.
- **FR-007**: Work MUST be bounded: each operator is at most O(n log n) in the target track's notes or the chord count, adds at most as many notes as there are editable notes (pedal: one per bar), and refuses results above 20 000 notes on one track.
- **FR-008**: The round-1 operators and their behaviour MUST remain unchanged; existing evolution tests and fixtures MUST pass unmodified.
- **FR-009**: Each operator MUST have an exact postcondition, tested: (a) declared change holds, (b) everything not declared is identical, (c) seed determinism, (d) full lock refusal and partial lock preservation.
- **FR-010**: The catalog MUST be part of the Qt-free, network-free core.

### Operator postconditions

Notation: E = editable notes of the target track in onset order (ties: lower pitch first); a, b = region start
and end tick; ppq = ticks per quarter; "in range" = inside the allowed pitch range (see Clarifications);
"scale" = the composition key's scale; "chord at t" = the chord event sounding at tick t. Unless stated, onset,
duration, velocity, articulation and identity of every note are preserved.

**Motif (pitch)** - change pitches only, unless stated:

| id | changes | precondition / error |
|----|---------|----------------------|
| motif.transpose_diatonic | every E note moves k scale steps (k in +-1..3 by seed; out-of-scale notes are first snapped to scale) | heptatonic scale; result in range (else -k tried, else out_of_range) |
| motif.transpose_chromatic | every E pitch + k semitones, k in +-1..5 | in range (else -k, else out_of_range) |
| motif.invert | p' = 2 * p0 - p, p0 = first E pitch | >= 2 distinct pitches; in range |
| motif.retrograde | pitch sequence reversed over the same onsets; pitch multiset preserved | sequence not a palindrome |
| motif.retrograde_inversion | inversion (as above) then retrograde | >= 2 distinct pitches; in range |
| motif.rotate_pitches | pitch i' = pitch (i+1) mod n; multiset preserved | >= 2 distinct pitches |
| motif.swap_adjacent | pitches of one adjacent pair with different pitches swapped | such a pair exists |
| motif.octave_note | one E note +-12 | in range |
| motif.octave_region | every E note +-12 (same direction) | in range |
| motif.contour_expand | p' = snap(p0 + 2 (p - p0)) | in range; some pitch changes |
| motif.contour_compress | p' = snap(p0 + trunc((p - p0) / 2)) | some pitch changes |
| motif.step_one_note | one E note moves one scale step up or down | heptatonic scale; in range |
| motif.repeat_previous_pitch | one E note i >= 1 takes the pitch of E note i-1 | pitches differ somewhere |
| motif.snap_to_scale | every out-of-scale E note snapped to scale (ties down) | some note out of scale |
| motif.snap_to_chord_tone | every E note whose pitch class is not in the chord at its onset moves to the nearest chord tone (ties down) | chords exist; some non-chord tone |
| motif.passing_tone | one E note i followed by note i+1 a third away (3 or 4 semitones) is halved; a new note fills the second half with the scale tone between them | duration >= 2; such pair exists; count +1 |
| motif.neighbor_embellish | one E note is halved; a new note fills the second half one scale step above | duration >= 2; heptatonic; in range; count +1 |
| motif.fragment_repeat | E notes in the second half of the region are removed; E notes of the first half are copied shifted by half the region | region >= 2 bars, even bar count; first half has notes |
| motif.sequence | E notes of the region's second bar are removed; E notes of its first bar are copied one bar later, one scale step higher | region >= 2 bars; first bar has notes; heptatonic; in range |

**Rhythm** - change onsets and/or durations, unless stated:

| id | changes | precondition |
|----|---------|--------------|
| rhythm.shift_later | one E onset + ppq/4, staying inside [a, b) | possible for some note |
| rhythm.shift_earlier | one E onset - ppq/4, staying >= a | possible for some note |
| rhythm.split_note | one E note (duration d >= 2) becomes d/2 plus a new note of d - d/2 at the same pitch/velocity | count +1 |
| rhythm.merge_repeated | two consecutive E notes with the same pitch, the first ending at or before the second, become one note spanning both | count -1 |
| rhythm.dot_note | one E duration grows to floor(1.5 d), not past the next onset on the track or b | growth possible |
| rhythm.halve_durations | every E duration d -> max(1, d / 2) | some d >= 2 |
| rhythm.legato | every E duration extends to the next later onset on the track (capped at b) | some duration grows |
| rhythm.quantize_sixteenth | every E onset rounds to the nearest multiple of ppq/4 (half rounds down, kept in [a, b)) | some onset off grid |
| rhythm.swing_eighths | every E onset on an off-beat eighth (onset mod ppq = ppq/2) moves later by ppq/6; durations clipped at b | such an onset exists |
| rhythm.syncopate | one E note on a beat (onset mod ppq = 0) moves an eighth earlier keeping its end | onset - ppq/2 >= a |
| rhythm.rest_insert | one E note removed | count -1 |
| rhythm.fill_gap | the longest gap (>= ppq/2) between consecutive E notes gets a new note at the gap start, duration min(gap, ppq), pitch and velocity of the preceding note | count +1 |
| rhythm.rotate_bar | in one region bar, every E onset rotates by ppq/4 inside the bar (wrapping); durations clipped at the bar end | bar has notes |
| rhythm.augment | onset' = a + 2 (onset - a), duration' = 2 d clipped at b; notes whose new onset >= b are removed | some note changes |
| rhythm.diminish | onset' = a + (onset - a) / 2, duration' = max(1, d / 2) | some note changes |

**Harmony** - change chord events only (start and duration preserved):

| id | changes | precondition |
|----|---------|--------------|
| harmony.substitute | one chord replaced by a diatonic or borrowed substitute of the existing substitution rules; roman, root, symbol and pitch classes consistent | a rule applies |
| harmony.tritone_substitute | one dominant-seventh chord (root, major third, minor seventh) gets root + 6, quality dominant seventh | such chord exists |
| harmony.relative_swap | one diatonic triad moves to the diatonic triad a third below | root in heptatonic scale |
| harmony.add_seventh | one triad gains its diatonic seventh | triad with root in heptatonic scale; quality exists |
| harmony.reduce_to_triad | one chord with more than three pitch classes reduced to its triad | such chord exists |
| harmony.sus4 | one major or minor triad: third replaced by the perfect fourth | such chord exists |
| harmony.first_inversion | one chord's bass becomes its third | chord with a third, not already |
| harmony.second_inversion | one chord's bass becomes its fifth | chord with a fifth, not already |
| harmony.root_position | one inverted chord's bass reset to the root | inverted chord exists |
| harmony.swap_adjacent | the content (symbol, roman, root, pitch classes, bass) of two adjacent editable chords with different content swapped | such pair exists |
| harmony.repeat_previous | one chord takes the content of the chord before it | contents differ |

**Arrangement**:

| id | changes | precondition |
|----|---------|--------------|
| arrangement.thin_alternate | E notes at odd positions (1, 3, 5, ...) removed | >= 2 E notes |
| arrangement.dropout | every E note removed | >= 1 E note |
| arrangement.octave_double | each E note gains a copy 12 above (or below when above is out of range) | some copy in range; size bound |
| arrangement.harmonize_third | each E note gains a copy a diatonic third above | heptatonic; some copy in range; size bound |
| arrangement.pedal_tonic | each region bar outside locked sections gains one whole-bar note on the key tonic below the track's lowest note (or the lowest in-range tonic) | pitched track; size bound |
| arrangement.copy_bar | E notes of one region bar are replaced by copies of the first region bar's notes, shifted | region >= 2 bars; first bar has notes |
| arrangement.change_program | the track's program changes to another program of the same role (notes untouched) | pitched, unlocked track |

**Expression** - change velocities, articulations, timing jitter or controller events:

| id | changes | precondition |
|----|---------|--------------|
| expression.velocity_up | v' = clamp(round(1.2 v), 1, 127) | some change |
| expression.velocity_down | v' = clamp(round(0.8 v), 1, 127) | some change |
| expression.crescendo | v' = clamp(v + round(-12 + 24 (onset - a) / (b - a)), 1, 127) | some change |
| expression.decrescendo | v' = clamp(v + round(12 - 24 (onset - a) / (b - a)), 1, 127) | some change |
| expression.accent_downbeats | notes on a bar start: v' = min(127, v + 15) | some change |
| expression.ghost_offbeats | notes off the beat grid (onset mod ppq != 0): v' = max(1, round(v / 2)) | some change |
| expression.humanize_velocity | v' = clamp(v + r), r uniform in -6..6 per note | some change |
| expression.humanize_timing | onset' = clamp(onset + r, a, b - 1), r uniform in -ppq/48..ppq/48 per note | some change |
| expression.flatten_velocity | every v' = round(mean v) | >= 2 distinct velocities |
| expression.articulation_staccato | articulation := staccato | some change |
| expression.articulation_legato | articulation := legato | some change |
| expression.articulation_accent_beats | notes on beats: articulation := accent | some change |
| expression.sustain_pedal | controller 64 events of the track inside [a, b) replaced by on (127) at each bar start and off (0) one tick before each bar end | pitched, unlocked track |
| expression.swell_cc11 | controller 11 events of the track inside [a, b) replaced by a linear ramp 64..127 at every beat of each bar | pitched, unlocked track |

### Key Entities

- **Mutation operator**: id, family, version, description, changes, preserves.
- **Mutation target**: track (index or automatic), start bar, bar count (0 = whole piece).
- **Mutation report**: operator id, track, region, drawn parameter, changed / added / removed note ids, changed chord indices, description.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Catalog size >= 50 unique operators (count reported), every family >= 5.
- **SC-002**: 100% of operators pass the seed, postcondition, full-lock and partial-lock tests on the reference fixtures.
- **SC-003**: 100% of error cases above return their typed error with the composition unchanged.
- **SC-004**: All pre-existing evolution tests and fixtures pass unmodified.
- **SC-005**: Applying all operators to the reference fixture with 5 seeds each completes within the normal unit-test time (well under 10 s).

## Non-Goals

- No claim that any mutation improves music; operators are moves, not judgments.
- No change to the round-1 evolution loop or its operator set; wiring the catalog into search is MG-279/MG-280.
- No learned or neural operators; no copied material.

## Assumptions

- Ranges use the existing default instrument range per track role.
- "Beat" uses the quarter-note grid (ppq) for grid-based expression and rhythm operators, documented per operator.
- Overlapping same-pitch notes produced by timing operators are allowed by the default overlap policy (warnings, not errors), as for the round-1 operators.
