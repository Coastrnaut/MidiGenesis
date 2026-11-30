# Feature Specification: MG-268 Expressive descriptors

**Feature Branch**: `worktree-agent-a44911bbfdb06deb1` (spec directory `268-mg-268-expressive-descriptors`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-268 Expressive descriptors: Add velocity contour correlation, dynamic range, articulation ratio, tempo deviation, phrase-end timing and accent consistency. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known dynamics fixtures and meaningful missing-data handling. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (offline, Qt-free, no new dependency).

- Q: When are dynamics "missing", and what happens then? → A: When every velocity the metric considers is identical (typical of step-sequenced or unrecorded MIDI). Velocity contour correlation, dynamic range and accent consistency then report unknown with "constant velocity: no dynamics recorded"; the other three never use velocity and are unaffected. A single declared tempo is data: tempo deviation 0, known.
- Q: Which notes and pairs define velocity contour correlation? → A: Pearson r between pitch and velocity over the melody-line notes (baseline policy: Lead, else the highest pitched track; top note per onset); unknown with fewer than 3 notes, constant velocity or constant pitch.
- Q: How are dynamic range and articulation measured exactly? → A: Dynamic range = max - min over bars of the mean velocity of pitched notes starting in the bar (bars with at least one such note; at least two bars). Articulation = mean over pitched notes that have a later onset in the same track of min(1, duration / (next distinct onset - start)).
- Q: How is tempo deviation weighted, and over which span? → A: Over musical time (ticks) from 0 to the end of the last note: mean BPM = tick-weighted mean of the tempo map's BPM; raw = tick-weighted mean |BPM - mean| / mean (relative deviation); unknown without notes.
- Q: How are phrase-end timing and accent consistency computed? → A: Phrase-end lengthening = mean over melody phrases (MG-266 rule) with at least 3 notes of last-note duration / mean duration of the phrase's other notes. Accent consistency = share of velocity variance explained by accent position (eta squared: 1 - within-position sum of squares / total sum of squares) over notes of all tracks on the MG-263 sixteenth grid (positions with at least 2 onsets only); unknown with constant velocity or no repeated position.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Dynamics that follow the music (Priority: P1)

A producer wants to know whether loudness follows the melodic contour (louder when the line rises), how
far the bar-to-bar loudness level moves (terraced or swelling dynamics, as opposed to note-to-note
spread), and whether accents fall on the same bar positions from bar to bar.

**Why this priority**: The baseline describes note-level velocity spread and a fixed phrase-arch shape;
none says whether dynamics are tied to the melody, to sections of the piece, or to a stable accent pattern.

**Independent Test**: velocities equal to the pitches of a rising and falling line correlate exactly (+1),
the inverse mapping gives -1; bars at velocity 60, 80, 100 have a dynamic range of 40; bars alternating
40/120 note by note have range 0 although their note-level spread is wide; an accent on the same position
in every bar explains all velocity variance (consistency 1), accents that swap position every bar explain
none (0).

**Acceptance Scenarios**:

1. **Given** the contour fixture, **When** computed, **Then** velocity contour correlation = +1 (and -1 for the inverse mapping).
2. **Given** the crescendo-by-bar fixture, **Then** dynamic range = 40 velocity steps; **given** the alternating fixture, **Then** dynamic range = 0 while the baseline velocity range is 80/127.
3. **Given** a repeated one-bar accent pattern, **Then** accent consistency = 1; **given** the swapped pattern, **Then** accent consistency = 0.

---

### User Story 2 - Articulation, tempo and phrase endings (Priority: P1)

A reviewer wants the typical note length relative to note spacing (staccato vs legato), how much the tempo
map deviates from its average, and whether phrase-final notes are lengthened.

**Independent Test**: half-length notes give articulation 0.5, legato 1.0; tempo 120 for the first half
of the music and 96 for the second half deviates by 12/108 = 1/9 of the mean; phrases whose last note is
twice as long as the others give phrase-end lengthening 2.0.

**Acceptance Scenarios**:

1. **Given** staccato and legato fixtures, **Then** articulation ratio = 0.5 and 1.0.
2. **Given** the two-tempo fixture, **Then** tempo deviation = 1/9; **given** a single tempo, **Then** tempo deviation = 0 (a steady declared tempo is data, not missing).
3. **Given** the phrase fixture, **Then** phrase-end lengthening = 2.0; without lengthening 1.0.

---

### User Story 3 - Meaningful missing-data handling (Priority: P1)

Step-sequenced or quantized MIDI often carries no dynamics at all (every velocity identical). The user must
see "no dynamics recorded" rather than a misleading zero or perfect score.

**Acceptance Scenarios**:

1. **Given** a melody whose velocities are all identical, **Then** velocity contour correlation, dynamic range and accent consistency are unknown with an explanation naming the constant velocity, while articulation, tempo deviation and phrase-end lengthening are still reported.
2. **Given** an empty composition, **Then** all six are unknown.
3. **Given** drums only, **Then** the melody- and pitch-based descriptors are unknown and accent consistency is reported if drum velocities vary.

### Edge Cases

- Velocity contour uses the melody line (baseline policy); a constant pitch line is unknown (no contour).
- Dynamic range uses the mean velocity of pitched notes starting in each bar; fewer than two bars with notes is unknown.
- Articulation uses each pitched track's next onset (gap > 0); overlapping notes count as fully legato (ratio capped at 1).
- Tempo deviation is weighted by musical time from the start to the end of the last note.
- Phrases follow the MG-266 rule (rests of at least one beat on the melody line); phrases with fewer than three notes are skipped.
- Accent positions use the sixteenth grid with the meter in effect; all tracks take part.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Add six metrics: velocity contour correlation, dynamic range, articulation ratio, tempo deviation, phrase-end lengthening and accent consistency, appended after the development family.
- **FR-002**: Each metric is registered with all fields as a neutral descriptor; values carry raw value, units, normalized value, confidence, unknown flag and explanation.
- **FR-003**: Missing dynamics (all considered velocities identical) make the three velocity-based metrics unknown with an explicit explanation; other missing inputs per US3 and Edge Cases.
- **FR-004**: Non-redundancy with `expression.velocity_range`, `expression.velocity_arc`, `expression.articulation_variety`, `expression.microtiming`, `rhythm.accent_alignment` and `rhythm.metric_accent_alignment` is documented with fixtures where they disagree.
- **FR-006**: Exact semantics per Clarifications (constant-velocity rule, melody-line Pearson, bar-mean range, capped gate ratio, tick-weighted relative tempo deviation, phrase-final duration ratio, eta-squared accent consistency).
- **FR-005**: The independent oracle recomputes all six on the seven reference fixtures with 0 mismatches; the 39 baseline values remain byte-identical.

### Key Entities

- **Bar dynamic level**: mean velocity of pitched notes starting in a bar.
- **Accent position**: (meter, sixteenth slot in bar) of a note onset.
- **Phrase**: melody-line notes between rests of at least one beat.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All dynamics, articulation, tempo and phrase fixtures reproduce the worked values within 1e-12.
- **SC-002**: 100% of the constant-velocity cases report unknown for the velocity-based metrics and known values for the others.
- **SC-003**: Oracle 0 mismatches; baseline 0 differences; registry 97 -> 103 metrics (target of at least 100 reached).

## Assumptions

- Normalizations: correlation (r + 1) / 2, dynamic range / 127, articulation as is, tempo deviation / 0.2 (clamped), phrase-end lengthening / 4 (clamped), accent consistency as is.
- Non-goals: no performance rendering or humanization, no perceptual loudness (velocity is not loudness), no claim that more expression is better.
- Read-only analysis; locks unaffected; offline; no new dependency. Depends on MG-263 (grid) and MG-266 (phrase rule).
