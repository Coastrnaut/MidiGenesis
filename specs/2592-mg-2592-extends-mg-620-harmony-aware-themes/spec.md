# Feature Specification: Chord-beat fit, section scale fit and harmony-relative themes (MG-2592)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2592-mg-2592-extends-mg-620-harmony-aware-themes`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2592 (R8-319; units CX007-0132, P-E-0145, RR19-0005, codex-wave-010:215, NA-0625), a rule-8 addition to
the passed MG-620 harmony-aware themes, started under owner decisions 311 and 323 (group R7-G061, evaluation). AC-1:
judge strong-beat fit against the chord beat @ chord-fit details. AC-2: realise an abstract melody against the chord @
melody track. AC-3: check chord fit against the section's scale vocabulary @ chord-fit details (test addition). AC-4:
a harmony-relative abstract theme melody (round 7 idea inventory, ideas.tsv:10).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which test case shows RELATIVE differs from TRANSPOSE? → A: A chord whose quality is outside the key: theme
  C-E-G-A over C major realised on A major. TRANSPOSE moves by the diatonic steps from C to A (the root A is in the
  scale) and gives A-C-E-F, keeping the scale's minor third; RELATIVE gives A-C#-E-F (roles land on the A major chord
  tones; the step note is one key-scale step above the fifth). On G7 (in key) both give G-B-D-E.
- Q: What is "the note sounding at a chord change" for the chord-beat share? → A: The note that starts at the change
  tick or started before it and still sounds; a chord change is the start tick of every chord event after the first
  whose root or pitch classes differ from the previous event's.
- Q: Which key does the section scale row use? → A: `sectionCadencesLocalKey`'s section key (declared key change wins,
  then the section's own notes-only estimate, then the song key), with its key source; the scale is that key's scale.
- Q: Where else do the new chord-fit fields appear? → A: Only in the `studio adherence` chord_fit block; the
  `midigenesis analyze` melodyChordFit list and the MCP schema text gain nothing in this feature.
- Q: Which chord does RELATIVE read the theme against? → A: The tonic triad of the plan's start key (the same reference
  TRANSPOSE uses); seventh role = the key's diatonic seventh above the tonic.

## Background

MG-620 added `FOLLOW HARMONY [name] SNAP|TRANSPOSE` for theme tracks: SNAP moves strong-beat non-chord tones to the
nearest chord tone; TRANSPOSE shifts the whole theme by the diatonic steps from the key tonic to each chord root. Its
strong beat is metric (beat 1, and beat 3 in a numerator-4 meter). Two gaps remain. In the chord-fit details, a note
that starts where a chord changes (the chord beat) is judged only if that tick happens to be a metric strong beat, and
the in-scale share uses the song's key, not the key the section is in. And a theme cannot be written as an abstract
shape (chord-tone roles and steps) that is realised freshly against each chord: TRANSPOSE keeps the theme's intervals
and so lands a third on a root when the chord quality changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fit at the chord beat (Priority: P1)

A producer reading the chord-fit details sees, per track, the share of chord changes at which the note sounding (or
starting) is a chord tone of the new chord, beside the existing strong-beat share.

**Why this priority**: AC-1; syncopated progressions change chords off the metric strong beats.

**Independent Test**: a planted song whose chords change on beat 2 of every bar; the melody holds a chord tone of the
old chord across each change: the strong-beat share is 1.0 while the chord-beat share is 0.0.

**Acceptance Scenarios**:

1. **Given** the planted song, **Then** `chord_beat_chord_tones` is 0.0 and `strong_beat_chord_tones` is unchanged at 1.0.
2. **Given** a change with no note sounding on the track, **Then** that change is not counted; with no counted change
   the share is null with reason "no note at any chord change".
3. **Given** no chord map, **Then** the share is null with "no chord map", like the other rows.

---

### User Story 2 - In scale for the section's key (Priority: P1)

The chord-fit details add a per-section in-scale share computed in the key in force in each section (declared key,
key change, or the notes-only estimate when none is declared), beside the song-key share.

**Why this priority**: AC-3; after a modulation, notes of the new key count as out of scale under the song key.

**Independent Test**: a planted song in C major that changes key to E major for section B, whose melody uses G# and
C#: the song-key in-scale share for section B is below 0.7, the section-key share is 1.0.

**Acceptance Scenarios**:

1. **Given** the planted song, **Then** `sections[B].in_scale_time` is 1.0 and its `key` is "E major"; the song-level
   `in_scale_time` is unchanged.
2. **Given** a song with one key and no key change, **Then** every section row equals the song-key share.
3. **Given** a song without sections, **Then** rows are the 8-bar windows of the existing section-cadence reading.

---

### User Story 3 - A harmony-relative theme (Priority: P2)

A composer writes `FOLLOW HARMONY <name> RELATIVE` on a theme track (the mode word follows an explicit harmony
name, as SNAP and TRANSPOSE do). The theme is read once against the chord it is written
over (the tonic chord of the plan's start key) as chord-tone roles (root, third, fifth, seventh) and scale steps
between them, and is realised against every sounding chord: a role lands on the same role of that chord, a step note
moves by the same number of scale steps from its preceding role note.

**Why this priority**: AC-2 and AC-4.

**Independent Test**: a theme C-E-G-A over C major realised on an A major chord gives A-C#-E-F (TRANSPOSE gives
A-C-E-F, a minor third on a major chord); on a G7 chord both give G-B-D-E.

**Acceptance Scenarios**:

1. **Given** the planted theme, **When** compiled with RELATIVE, **Then** the melody track bars over A major read
   A C# E F and over G7 read G B D E.
2. **Given** a seventh role over a triad, **Then** it lands on the root an octave up.
3. **Given** a plan without RELATIVE, **Then** compile output is byte-identical to before (stored songs replay
   unchanged).
4. **Given** a note over no chord, **Then** it stays as written.

### Edge Cases

- Locked notes and locked tracks keep their pitches (as for SNAP and TRANSPOSE).
- Notes fold by octaves into 0..127.
- A theme note that is neither a chord tone nor in the key's scale is a chromatic step: it keeps its semitone offset
  from the preceding role note.
- The chord-beat share counts each chord change once per track; ties of simultaneous notes count as a chord tone if
  any sounding note is one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The chord-fit details MUST add per track `chord_beat_chord_tones` (counted chord changes where a sounding
  note is a chord tone of the new chord / counted changes) and `chord_beat_changes` (the counted changes), with null and
  `chord_beat_reason` as in US1.
- **FR-002**: The chord-fit details MUST add `sections`: per section (or window) per track the in-scale share in the key
  in force, with the key name and its source.
- **FR-003**: Existing per-track fields (chord_tone_time, strong_beat_chord_tones, in_scale_time, span fields) and every
  registry metric value MUST stay byte-identical.
- **FR-004**: MGL MUST accept `FOLLOW HARMONY <name> RELATIVE` and realise it as in US3; SNAP and TRANSPOSE are unchanged.
- **FR-005**: Plans without RELATIVE compile byte-identically; the grammar, JSON form and formatter carry the new mode.
- **FR-006**: No registry row, no CHART input change; the new fields are descriptive with no pass line.
- **FR-007**: Offline and deterministic; tests use planted songs only.

### Key Entities

- **Chord-beat share**: track, counted changes, chord-tone changes, share or null with reason.
- **Section scale row**: section, key, key source, per-track in-scale share.
- **Role note**: role (root, third, fifth, seventh) or step offset from the preceding role note.

## Success Criteria *(mandatory)*

- **SC-001**: The three planted cases give exactly the expected values; with MG-620 behaviour each test fails.
- **SC-002**: Every existing MGL golden and chord-fit test passes unchanged.

## Assumptions

- The chord-fit details are the `chord_fit` block of `studio adherence` (src output already lists per-track fit).
- The key in force per section uses the MG-1985 / MG-2035 section key reading.
- Size about 4 h: split proposed into MG-2592a (US1 + US2, chord-fit details, 1.5 h) and MG-2592b (US3, RELATIVE
  mode, 2.5 h).
