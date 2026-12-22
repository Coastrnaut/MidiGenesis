# Feature Specification: Voice-leading details for polyphonic parts, intended parallels and part distance

**Feature Branch**: `feat/g-critique-4`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2700, the part MG-742 left open: voice separation inside polyphonic tracks; a style target such as intentional
power-chord parallels; crossing proportion and inter-stream interval per track pair; the leading-tone rule only for modes with a
leading tone; the no-change golden and the aggregate equality as joined assertions; the notes-to-chord labels and every named command
checked separately.

## Context

MG-742 finds voice-leading events with their bar and beat. Three things limit it for real songs. A song with one polyphonic part is
refused as a whole. Power chords move in parallel fifths on purpose, yet every one is a finding. And the descriptive leading-tone rate
counts the semitone below the tonic even in modes that have no leading tone. This feature adds a details view for these cases. The
frozen definitions, the existing report and the metric values do not change.

## Clarifications

### Session 2026-12-21

Answered with documented defaults (all reversible lead decisions; no person was asked).

- Q: Which part of a pair is the higher one? → A: The one with the higher median pitch, as in the metric; parts with equal medians have no order.
- Q: What does a pair without an order show? → A: Moments and the mean distance between the two parts' nearest notes, no crossings and no share; it is left out of the totals.
- Q: Is an intended parallel hidden? → A: No, it is moved to its own list with its bar and beat.
- Q: Does the style change the frozen report? → A: No; the report without details never sees the style.
- Q: What counts as a power chord? → A: A root with its fifth, octave or both, in any octave, and no other pitch class.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check a song with polyphonic parts (Priority: P1)

A musician checks a song whose guitar plays chords.

**Why this priority**: most real songs have such a part and get no voice-leading report today.

**Independent Test**: check a planted song with one two-note part.

**Acceptance Scenarios**:

1. **Given** a song with a chord part, **When** details are asked for, **Then** the part is read as lines, the report names the part and
   its number of lines, and findings name the line they are in.
2. **Given** the same song, **When** details are not asked for, **Then** the result is byte-identical to before.

### User Story 2 - Keep intended parallels apart (Priority: P1)

A metal guitarist writes power chords and does not want each one reported as a mistake.

**Why this priority**: hundreds of intended events hide the few that matter.

**Independent Test**: a planted riff of three power chords and one unintended parallel between two parts.

**Acceptance Scenarios**:

1. **Given** the style `power_chords`, **When** a part moves from one power chord to another, **Then** its parallel fifths and octaves are
   listed as intended and not as findings.
2. **Given** the same style, **When** two different parts move in parallel fifths, or a part moves full triads, **Then** they stay findings.
3. **Given** no style, **When** checked, **Then** nothing is listed as intended.

### User Story 3 - See how far parts are apart and how often they cross (Priority: P2)

A producer wants to know which two parts get in each other's way.

**Why this priority**: one number per song does not show which parts collide.

**Independent Test**: planted parts with a known number of shared moments, crossings and distances.

**Acceptance Scenarios**:

1. **Given** two parts that sound together at 4 moments and cross at 1, **When** checked, **Then** the pair shows 4 moments, 1 crossing, a
   share of 0.25 and the mean distance in semitones.
2. **Given** two parts that never sound together, **When** checked, **Then** share and distance are shown as not available.

### User Story 4 - No leading-tone finding without a leading tone (Priority: P2)

A song in Mixolydian has a flat seventh, so the semitone below the tonic is not a leading tone.

**Why this priority**: such a finding is wrong.

**Independent Test**: the same melody declared in major and in Mixolydian.

**Acceptance Scenarios**:

1. **Given** a song in Mixolydian, Dorian, Phrygian, Aeolian (natural minor) or Locrian, **When** checked, **Then** the details say that the rule does not
   apply, how many metric findings that leaves out, and list none.
2. **Given** a song in major, Lydian or a minor key, **When** checked, **Then** the rule applies and the count equals the metric report.
3. **Given** a song that changes from major to Mixolydian, **When** checked, **Then** each finding is judged by the key at its bar.

### Edge Cases

- A song without pitched notes gives no pairs and no lines.
- A style without details, or an unknown style, is refused.
- A note list instead of a song has no details; the request is refused.
- Parts with the same median pitch have no declared order; the pair shows a distance and no crossing share.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song check MUST offer a details view. Without it the output MUST stay byte-identical.
- **FR-002**: The details MUST hold the version 2 definitions report, which reads a polyphonic part as lines, and MUST list each split part
  with its number of lines.
- **FR-003**: With the style `power_chords`, a parallel fifth, octave or unison between two lines of one part MUST be listed as intended
  when the part sounds only a root and its fifth or octave at both moments. All other parallels MUST stay findings.
- **FR-004**: The details MUST show, per pair of pitched parts, the shared moments (note starts of any pitched part at which both sound),
  the crossings, their share, and the mean distance between the higher part's lowest and the lower part's highest note in semitones.
  A pair without an order has no crossings and no share. Crossings and moments added over all ordered pairs MUST equal the counts of the metric `voice.crossing_rate`.
- **FR-005**: The details MUST judge each leading-tone finding of the metric reading by the key at its bar, and MUST report the number
  that applies, the number left out and the keys at those places. A finding applies when its key has a leading tone and its pitch is that
  leading tone.
- **FR-006**: A value that cannot be computed MUST be shown as not available, never as 0.
- **FR-007**: One check MUST prove on the 24 reference songs, song by song, both that the six voice metrics equal the committed baseline and
  that findings by observations equal each rate.
- **FR-008**: The chord names derived from notes MUST be checked against a planted table for the triads and sevenths of a major and a minor
  key, and an unknown chord MUST get an empty name.
- **FR-009**: Every `studio theory` command MUST have its own passing and refusing case in one check, and a new command without a case MUST
  fail that check.
- **FR-010**: Everything runs offline and changes no song, metric, metric version or frozen definition.

### Key Entities

- **Split part**: a part and its number of lines.
- **Intended parallel**: a parallel event that the chosen style asks for.
- **Part pair**: two parts with moments, crossings, share and distance.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A song with a chord part gets a voice-leading report instead of a refusal.
- **SC-002**: In the planted riff all intended parallels are kept apart and the one unintended parallel is found.
- **SC-003**: Existing reports, metric values and goldens change by 0 bytes.
- **SC-004**: Each planted fault (triads counted as intended, a pair total off by one, a Mixolydian leading tone, an untested command) fails a
  check.

## Assumptions

- Lines come from the separation rule `sep/1` that version 2 of the definitions already fixes; no new separation is invented.
- A key named minor, harmonic minor or melodic minor keeps the rule: its raised seventh is a leading tone. A key named natural minor does
  not.
- The details are observations for a musician, not verdicts.
