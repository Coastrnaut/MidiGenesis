# Feature Specification: Played-harmony report beside the harmony metrics (MG-2303)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2303-mg-2303-extends-mg-078-harmony-metrics`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2303 (R8-030; units CX012-0218, CX012-0219, CX012-0225, CX016-0087), a rule-8 addition to the passed
MG-078 harmony metrics, started under owner decisions 311 and 323 (scheduling group R7-G061, evaluation). AC-1: measure
harmonic change at the actual bar @ harmonic-rhythm-metric. AC-2: separate melody and voicing chord-fit proportion @
chord-fit-details (test addition). AC-3: show observed chord transitions @ harmony-transition-report. AC-4: compare
declared harmony with the exported accompaniment @ harmony-report.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which track roles form the melody and the voicing groups? → A: Melody = Lead. Voicing = Chords, Pad, Piano,
  Strings, Guitar. Bass, Arpeggio, Winds, Brass and Other stay per-track only (they can be melodic or harmonic;
  grouping them would guess).
- Q: What is the product name of the report? → A: A new studio command `studio harmony --score FILE [--json]` (also
  `--project DIR` and `--input FILE.mid`, as `studio adherence`), printing schema `midigenesis.harmony_report/1`.
- Q: How are group shares weighted? → A: By each track's sounding time inside chord spans (the denominator of
  chord_tone_time), so a group share equals the share of the group's notes taken together.
- Q: Is the played chord also needed when no chord track exists? → A: Yes: played changes and transitions come from
  notes only; the declared columns and agreement are null with "no declared chords".
- Q: Does the AC-1 "metric" become a registry metric? → A: No. A registry metric (or changing
  harmony.harmonic_rhythm_regularity) needs a research ruling; this feature reports played changes descriptively and
  marks the metric part as needing that ruling.

## Background

MG-078's harmony metrics read the declared chord track: `harmony.harmonic_rhythm_regularity` is computed from the
chord events' durations, not from where the played notes actually change harmony. The chord-fit details of
`studio adherence` list each track's fit, but nothing groups the melody against the voicing tracks, and no test asserts
that the two are kept apart. No report shows which chord transitions the music actually plays, or where the exported
accompaniment departs from the declared harmony. The one-triad-per-bar reading of the MG-1472 harmony overlay already
infers a chord per bar from the notes; this feature reports from it, without changing any metric.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Where the harmony actually changes (Priority: P1)

A producer asks for the harmony report of a song and sees, per bar, the chord the notes play and whether it changed from
the previous bar, with the number of changes and the bars where they happen.

**Why this priority**: AC-1; "harmonic change" in the declared chord track can differ from what is played.

**Independent Test**: a planted song whose chord track declares a change every bar while the accompaniment holds one
chord for bars 1-2 and changes at bar 3: the report lists played changes at bar 3 only, and the declared changes at
bars 2 and 3.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** the report is made, **Then** `played_changes` lists bar 3 and
   `declared_changes` lists bars 2 and 3.
2. **Given** a bar with no pitched note, **Then** it is "no chord data" and neither counts as a change nor breaks the
   comparison of its neighbours.
3. **Given** any song, **Then** the registry value of `harmony.harmonic_rhythm_regularity` is unchanged.

---

### User Story 2 - Melody fit apart from voicing fit (Priority: P1)

The chord-fit details of `studio adherence` group the tracks into melody (Lead role) and voicing (Chords, Pad, Piano,
Strings, Guitar roles) and give each group's time-weighted chord-tone share; bass and other roles stay listed
per track only.

**Why this priority**: AC-2; a strong voicing fit can hide a weak melody fit in a mixed figure.

**Independent Test**: a planted song with a melody whose chord-tone time is 0.40 and a pad whose chord-tone time is
1.00: the melody group reads 0.40, the voicing group 1.00, and the per-track values are unchanged.

**Acceptance Scenarios**:

1. **Given** the planted song, **Then** `chord_fit.groups.melody.chord_tone_time` is 0.4 and
   `chord_fit.groups.voicing.chord_tone_time` is 1.0.
2. **Given** a song with no melody-role track, **Then** the melody group is null with the reason "no melody track".
3. **Given** a song with no chord map, **Then** both groups are null with "no chord map", as the per-track rows are.

---

### User Story 3 - The chord transitions the music plays (Priority: P2)

The harmony report lists every played transition (from chord, to chord, count, first bar), in order of first
appearance.

**Why this priority**: AC-3.

**Independent Test**: a planted accompaniment C | F | G | C | F | G: transitions C->F (2, bar 2), F->G (2, bar 3),
G->C (1, bar 4).

**Acceptance Scenarios**:

1. **Given** the planted song, **Then** the transitions and counts are as above.
2. **Given** repeated bars of one chord, **Then** no self-transition is listed.

---

### User Story 4 - Declared harmony against the exported accompaniment (Priority: P2)

The harmony report compares, per bar, the declared chord with the chord the exported accompaniment plays, and gives the
share of comparable bars that agree and the bars that disagree.

**Why this priority**: AC-4; a plan can declare one progression while the generated parts play another.

**Independent Test**: a planted song whose declared chords are C F G C and whose accompaniment plays C F Em C: agreement
3 of 4, disagreement at bar 3 (declared G, played Em).

**Acceptance Scenarios**:

1. **Given** the planted song, **Then** `agreement` is 0.75 with bar 3 listed.
2. **Given** a bar without a declared chord or without chord data, **Then** it is not comparable and is not counted.
3. **Given** the report is read from a stored project or an imported MIDI file, **Then** the same comparison is made
   from the stored chord track; a MIDI file with no chord track has no declared chords and says so.

### Edge Cases

- Equality of declared and played chords compares root pitch class and triad quality (major, minor, diminished,
  augmented); sevenths and tensions are ignored.
- Drums and percussion are never read.
- A declared chord change inside a bar: the chord sounding on beat 1 of the bar is the declared chord of that bar.
- Modulations: the played chord is read in the key in force at that bar (as the harmony overlay does).
- Stored projects and songs replay unchanged; reports are read-only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A new read-only harmony report MUST list per bar the declared chord, the played chord (or "no chord
  data"), and the bars where each changes (`declared_changes`, `played_changes`).
- **FR-002**: The report MUST list played transitions (from, to, count, first bar) in order of first appearance, with no
  self-transitions.
- **FR-003**: The report MUST give the agreement share of comparable bars and list disagreeing bars with both chords.
- **FR-004**: The `studio adherence` chord-fit details MUST add `groups` with `melody` and `voicing` time-weighted
  chord-tone shares; per-track rows, the threshold and `in_outcome` stay byte-identical.
- **FR-005**: No metric value changes, no registry row is added, nothing the CHART reads changes. Making
  `harmony.harmonic_rhythm_regularity` (or any registry metric) read played changes is out of scope and **needs a
  research or owner ruling**; only the report is planned.
- **FR-006**: The report is offline and deterministic; tests use planted songs only.
- **FR-007**: The report MUST carry a note that it is descriptive (one triad read per bar from the notes) and not a
  quality judgement; it has no pass line.

### Key Entities

- **Harmony report bar**: bar, declared chord, played chord or state, declared-change flag, played-change flag.
- **Transition**: from, to, count, first bar.
- **Agreement**: comparable bars, agreeing bars, share, disagreeing bars.

## Success Criteria *(mandatory)*

- **SC-001**: Each of the four planted songs gives exactly the expected report values; with MG-078 behaviour (no report,
  no groups) the tests fail.
- **SC-002**: All existing harmony metric values and `studio adherence` per-track rows are byte-identical on the
  existing fixtures.

- **SC-003**: The report of a 200-bar, 16-track song completes in under 1 second on the machine of record (measured
  and recorded once; the automated test only fails above 5 seconds so a loaded gate machine does not flake).

## Assumptions

- The played chord is the MG-1472 overlay's one-triad-per-bar reading.
- The report is the new studio command `studio harmony` (schema `midigenesis.harmony_report/1`).
- Size: about 3 h; split proposal: AC-2 alone (adherence groups, 1 h) and AC-1/3/4 (report, 2 h).
