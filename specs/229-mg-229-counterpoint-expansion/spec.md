# Feature Specification: MG-229 Counterpoint expansion

**Feature Branch**: `worktree-agent-afce6d7f0e324032b` (spec directory `229-mg-229-counterpoint-expansion`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-229 Counterpoint expansion: Implement second-species, third-species, fourth-species suspension, florid, invertible two-part, contrary-motion and rhythmic imitation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Seven strategies with style-dependent rules, playable range and independence. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default, not an owner approval. No genuine blockers.

- Q: How is the register split into playable voice ranges? → A: With mid = (low + high) / 2, the lower voice uses [low, mid + 2] and the upper voice [mid - 2, high]; the lower line starts on the tonic nearest mid - 5 (at least 2 semitones inside its range). The invertible strategy, whose voices must stay within a ninth, uses [low, mid + 5] and [mid - 5, high] with the tonic nearest mid - 2.
- Q: Which intervals count as consonant and perfect? → A: Consonant: interval classes 0, 3, 4, 7, 8, 9 (unison/octave, thirds, fifth, sixths) with the upper voice not below the lower; perfect: classes 0 and 7. The fourth above the lower voice is a dissonance in two voices.
- Q: What are "structural sonorities" for parallels and similar motion? → A: Downbeats for second, third, florid species and imitation; every note for first-species-based strategies (contrary, invertible); every upper-note onset for fourth species.
- Q: How bounded is the search and what happens when it fails? → A: At most 300,000 search nodes per line and up to 16 attempts with a fresh lower line from the same seeded stream; then `counterpoint.infeasible` with the reason (bound reached or no solution).
- Q: How are the two voices distinguished in the rendered notes? → A: The lower voice has velocity 70 and the upper 82; tests read the voices through the public API and check that the notes are exactly their union.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two-voice counterpoint in a chosen species (Priority: P1)

A composer wants a two-voice passage: a slow lower line (cantus firmus) and a counterpoint above it
in second species (two notes per bar), third species (four), fourth species (syncopated
suspensions) or florid (mixed rhythms). Each species follows its own rules for consonance and
dissonance; both voices stay in playable ranges and remain independent.

**Why this priority**: Four of the seven strategies; the existing catalog only has first species.

**Independent Test**: For each species, the two voices obey the shared playability/independence rules and the species' own rhythm and dissonance rules on several keys, metres and seeds.

**Acceptance Scenarios**:

1. **Given** D minor over 8 bars and second species, **When** it runs, **Then** the upper voice has two notes in every bar but the last, every downbeat is consonant and every weak-beat dissonance is approached and left by step.
2. **Given** fourth species, **When** it runs, **Then** the upper notes start at mid-bar and are tied over the barline, at least one downbeat is a prepared dissonant suspension, and every suspension resolves down by step to a consonance.

### User Story 2 - Special two-part techniques (Priority: P1)

A composer wants counterpoint that can be inverted at the octave, counterpoint in strict contrary
motion, or a voice that imitates the other's rhythm one bar later.

**Independent Test**: Invertible output restates its first half with the voices exchanged at the octave and both halves are valid; contrary output moves the voices in opposite directions at every change; imitation output repeats the leader's bar rhythms one bar later.

**Acceptance Scenarios**:

1. **Given** the invertible strategy over 8 bars, **When** it runs, **Then** bars 5-8 have the lower voice equal to the first-half upper voice an octave lower and the upper voice equal to the first-half lower voice, with only thirds and sixths inside each statement.
2. **Given** the rhythmic-imitation strategy, **When** it runs, **Then** the upper voice's onset pattern in bar k+1 equals the lower voice's pattern in bar k for every bar but the last.

### User Story 3 - Explicit failures (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a register narrower than 24 semitones, **When** any strategy runs, **Then** it fails with `counterpoint.infeasible`.
2. **Given** fewer than four bars (six for invertible), **When** a strategy runs, **Then** it fails with `counterpoint.infeasible`.

### Edge Cases

- Metres 3/4 and 6/8: bar subdivisions use quarters of the bar length; half-bar points are the bar midpoints.
- Odd span for the invertible strategy: a closing tonic octave fills the last bar.
- The rule search is bounded; exhausting it is a typed failure, never a rule-breaking result.
- Context chords are not used and never modified.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every strategy MUST expose its two voices (lower, upper) as monophonic note lists; the rendered notes are exactly their union.
- **FR-002 (playable range)**: Voices MUST stay diatonic inside the register, the lower voice in the lower part and the upper voice in the upper part; each voice's ambitus is at most 16 semitones; melodic intervals are non-zero, never a tritone, and at most 8 semitones or exactly an octave.
- **FR-003 (independence)**: The upper voice MUST stay above the lower voice (unison only at the first and last notes of a statement), at most 19 semitones apart; consecutive structural sonorities never form parallel perfect intervals (same class of unison/octave or fifth with both voices moving); no more than 3 consecutive structural motions are similar.
- **FR-004 (cadence frame)**: The first upper note forms a perfect consonance; the last upper note forms an octave or unison with the lower voice's tonic and is approached by step; the lower line runs from the tonic to the tonic through the supertonic.
- **FR-005**: `cpx_second_species`: two equal upper notes per bar (one in the last bar); downbeats consonant; weak dissonances only as stepwise passing or neighbour tones.
- **FR-006**: `cpx_third_species`: four equal upper notes per bar (one in the last bar); same consonance and dissonance rules.
- **FR-007**: `cpx_fourth_species`: upper notes start at mid-bar and are tied over the next downbeat (except the last two notes); each note is consonant where it starts; a dissonance at the tied downbeat is a suspension (not a tritone) resolved down by one or two semitones to a consonance; at least one suspension.
- **FR-008**: `cpx_florid`: per-bar patterns drawn from whole, two halves, four quarters, half + two quarters, two quarters + half, with at least three different patterns; downbeat consonance and stepwise dissonance handling.
- **FR-009**: `cpx_invertible_octave`: a first-species statement over half the span using only thirds and sixths inside (unison or octave at both ends), then the same pair inverted at the octave (the counterpoint an octave lower, or the cantus an octave higher, seeded); both statements satisfy FR-002..FR-004.
- **FR-010**: `cpx_contrary_motion`: first species in which the voices move in opposite directions at every change.
- **FR-011**: `cpx_rhythmic_imitation`: the upper voice starts with a whole bar and then repeats the lower voice's bar rhythm one bar later; at least two different leader patterns; every sonority at a downbeat or half-bar point is consonant; other notes move by step.
- **FR-012**: Strategies MUST fail with `counterpoint.infeasible` for a register under 24 semitones, too few bars, or an exhausted search bound, and `counterpoint.unknown_strategy` for an unknown id in the voices API.
- **FR-013**: Deterministic per seed; baseline and earlier round-2 fingerprints unchanged; catalog 170 -> 177; core Qt-free.

### Key Entities

- **Voice note**: start, duration, pitch.
- **Two voices**: lower (cantus firmus or leader) and upper (counterpoint or follower).

## Success Criteria *(mandatory)*

- **SC-001**: 7 strategies x 5 seeds x 4 contexts satisfy FR-002..FR-004 and their own rule (100%), with at least 3 distinct outputs per 5 seeds.
- **SC-002**: Each strategy's own rule fails for each of the other six on at least one seed in at least one context.
- **SC-003**: Typed failures for narrow registers and short spans (100%).
- **SC-004**: Catalog 170 -> 177, zero aliases, 118/118 baseline fingerprints unchanged.

## Assumptions

- Provenance: species counterpoint (Fux 1725, as presented in Jeppesen, *Counterpoint*, and Salzer & Schachter, *Counterpoint in Composition*), invertible counterpoint and imitation from counterpoint pedagogy. Thresholds, the search and patterns are original; no exercise or melody is copied. The existing first-species generator stays unchanged.
- Non-goals: three or more voices, canon and fugue (MG-230), modal cadence formulas, text setting.
