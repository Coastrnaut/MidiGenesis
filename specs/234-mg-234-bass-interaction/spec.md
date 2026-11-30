# Feature Specification: MG-234 Bass interaction

**Feature Branch**: `worktree-agent-ab34fa5a0a9654c76` (spec directory `234-mg-234-bass-interaction`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-234 Bass interaction: Implement contrary-to-lead bass, syncopated anticipations, chromatic approach walking, delayed-root bass, pedal-to-walking transition and call-response bass. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six strategies with chord/pulse constraints. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker was found (no rights, credentials, spend or network involved).

- Q: Where does the contrary bass get its lead, given that a strategy only receives the context and not other tracks? → A: The registered strategy uses the documented guide lead (FR-003), re-derived independently in the tests; a direct interface takes any lead (sorted, non-overlapping notes) so a caller with a real lead track can use it. No other track is read or modified.
- Q: How is "moves in the opposite direction" measured? → A: By the sign of the pitch difference between consecutive notes: lead up (> 0) requires bass strictly down, lead down requires bass strictly up; a repeated lead pitch is not a move and is excluded from the 75% ratio.
- Q: Which chord does the chord-tone constraint use for a note that anticipates a chord change? → A: The chord sounding half a beat after the note's onset (the chord it anticipates); every other note uses the chord at its onset. Chromatic approach tones on the last two beats of a walking bar are exempt from the chord-tone constraint by design.
- Q: Why must the register span at least 15 semitones? → A: The chromatic walk places roots inside [low + 2, high - 2] so both approach tones fit; a window of at least 12 pitches is needed for every pitch class to be available, which requires high - low >= 15. The same minimum is used for all six strategies so the error contract is uniform.
- Q: What varies with the seed, and how much variety is required? → A: Contrary: choice between the two nearest contrary chord tones; anticipation: count and placement of off-beat fills and their chord tones; walk: approach side and inner chord tones; delayed root: the non-root tone and the entry beat; pedal-to-walking: pedal unit and walking pitches; call-response: the response rhythm and pitches. At least two distinct outputs in five seeds are required for every strategy and context.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bass lines that interact with harmony and pulse (Priority: P1)

A producer wants bass lines that do more than state the chord root on the beat: a bass that anticipates each
chord change by half a beat and ties over the barline, a walking line that approaches every new root with a
two-note chromatic run, a bass that withholds the root from the downbeat and lets it arrive later, and a pedal
that gives way to a walking line halfway through the section. Each line must respect a stated chord constraint
(which notes must be chord tones) and a stated pulse constraint (which grid positions may carry onsets).

**Why this priority**: Four of the six strategies; the existing bass styles state roots on the beat or the bar.

**Independent Test**: For each strategy a structural property read only from the notes and the context (chord
roots, beats) holds over seeds and metres, and fails for the other strategies and for comparable existing bass
strategies.

**Acceptance Scenarios**:

1. **Given** the syncopated anticipation strategy, **When** it runs, **Then** for every bar after the first a note with the pitch class of that bar's chord root starts exactly half a beat before the barline and sustains across it, no note starts on that barline, and every other onset except the first bar's downbeat lies on an off-beat half-beat position.
2. **Given** the chromatic approach walk, **When** it runs, **Then** there is exactly one note per beat, every bar's first note has the pitch class of the bar's chord root, and the last two notes of every bar except the last are two and one semitones away (same side) from the next bar's first note.
3. **Given** the delayed-root bass, **When** it runs, **Then** every bar has exactly two notes: a chord tone that is not the root on the downbeat, and the root entering on a later beat no later than the middle of the bar and held to the end of the bar.
4. **Given** the pedal-to-walking transition, **When** it runs over 8 bars, **Then** bars 1-4 hold one pitch with the key's tonic pitch class in a constant rhythm (whatever the chords), and bars 5-8 have one note per beat, the chord root on each downbeat, no repeated adjacent pitch and adjacent steps of at most 7 semitones.

### User Story 2 - Bass in dialogue with a lead (Priority: P1)

A producer wants the bass to react to a melody: moving against the melody's direction, or leaving space while
the melody calls and answering in the gaps.

**Why this priority**: The two interaction strategies named in the scope.

**Independent Test**: The contrary bass is checked against a reference lead (the documented guide lead, re-derived
independently in the tests, or any lead supplied directly); the call-response bass is checked bar by bar.

**Acceptance Scenarios**:

1. **Given** a lead line (the documented guide lead when no lead is supplied), **When** the contrary bass runs, **Then** the bass has one note at each lead onset, every bass note is a chord tone, and whenever the lead moves the bass moves in the opposite direction unless no chord tone exists in that direction within an octave inside the register; for the guide lead at least 75% of the lead's moves are answered contrarily (a supplied lead is held only to the per-move rule, since a long one-directional lead must hit the register edge).
2. **Given** the call-response bass, **When** it runs, **Then** every even-numbered bar (1st, 3rd, ...) holds a single root for the whole bar (space for the call), and every odd-numbered bar is a response of 3-5 chord tones that starts at least one beat after the barline, with the same onset pattern in every response bar.

### User Story 3 - Explicit failures and preserved history (Priority: P1)

1. **Given** fewer than two bars, or a register narrower than 15 semitones, **When** any strategy runs, **Then** it fails with `bass_interaction.infeasible`; an unknown strategy id at the pattern interface fails with `bass_interaction.unknown_strategy`; an empty or overlapping supplied lead fails with `bass_interaction.infeasible`.
2. **Given** the catalog after the feature, **Then** the 118 frozen baseline fingerprints and all earlier round-2 fixtures are unchanged and the catalog grows from 202 to 208.

### Edge Cases

- Metres 2/4, 3/4, 4/4 and 6/8 use the time map's beat (an eighth in 6/8) and a half-beat grid.
- Without harmony, the chord is the key's tonic triad (degrees 1-3-5) and its root is the key tonic.
- Odd number of bars: the call-response bass ends with a call bar; pedal-to-walking uses floor(bars / 2) pedal bars.
- The last bar of the chromatic walk approaches the root of its own chord (as if the progression repeated); only bars with a following bar in the span are checked for the approach.
- Context chords (locked or not) are read only and never modified.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (common)**: Six strategies, category `bass`, role Bass, version 1; output is monophonic (no overlapping notes), inside the span and the register, velocities 1-127; the registered strategies put every onset on the half-beat grid (a bass built against a directly supplied lead follows that lead's onsets inside the span); deterministic per seed.
- **FR-002 (chord)**: "Chord" at tick t is the context chord at t, or the key's tonic triad without harmony; "root" is that chord's root (key tonic without harmony). An anticipating note is checked against the chord half a beat after its onset; chromatic approach tones are exempt from the chord-tone rule. "Moves" compares the sign of consecutive pitch differences; repeated lead pitches are not moves.
- **FR-003 `bi_contrary_to_lead`**: guide lead (when no lead is supplied): one note per beat in 67..84, first note the lowest chord tone >= 72, then moving to the next chord tone up for beats whose index j has floor(j / 3) even and down otherwise, reversing for that step when no chord tone exists in that direction. Bass: one note at each lead onset lasting to the next onset (the last to the span end), the first the root pitch nearest to low + 3 (high - low) / 5 (lower pitch on ties; the guide lead first rises, so the bass first falls); when the lead moves, a chord tone strictly in the opposite direction within 12 semitones (the nearest; with probability 1/4 the second nearest when it lies within 7 semitones of the previous bass note); if none exists, the nearest chord tone in the lead's direction; when the lead repeats, the same pitch if still a chord tone, else the nearest chord tone.
- **FR-004 `bi_syncopated_anticipation`**: bar 1 starts with the root on the downbeat (one beat); for every later bar, the bar's root sounds from half a beat before the barline for one and a half beats; no onset on those barlines; 1..min(3, free slots) seeded off-beat (odd half-beat) onsets of current chord tones, half a beat long, between the end of the tied note and the next anticipation (a 3/4 bar has one free slot).
- **FR-005 `bi_chromatic_walk`**: one note per beat; beat 1 = bar root placed inside [low + 2, high - 2] nearest to the previous bar's root (the first nearest low + (high - low) / 3; lower pitch on ties); the last two beats are T -/+ 2 and T -/+ 1 semitones (side seeded per bar) where T is the next bar's root pitch (own root for the last bar); other beats are seeded current-chord tones; bars with fewer than 3 beats use a single approach tone T -/+ 1.
- **FR-006 `bi_delayed_root`**: per bar two notes: a seeded non-root chord tone on the downbeat lasting k beats, then the root from beat k to the bar end, k seeded in 1..floor(beats / 2).
- **FR-007 `bi_pedal_to_walking`**: P = floor(bars / 2) pedal bars on one tonic pitch with a seeded constant unit (half beat or one beat); then one note per beat with the chord root on each downbeat (placed first, nearest the previous root), other beats seeded diatonic pitches within 7 semitones of both neighbours and equal to neither (inner beat k also stays within 7 (beats - k) semitones of the next root so it remains reachable); the no-repeat rule applies inside the walking half.
- **FR-008 `bi_call_response`**: even bar index: the root for the whole bar; odd bar index: one seeded response rhythm (3..min(5, free slots) onsets on the half-beat grid, none in the first beat; a 2/4 bar has only 2 free slots and gets 2) used for all response bars, each note a seeded current-chord tone lasting to the next onset or bar end.
- **FR-009**: Typed errors `bass_interaction.infeasible` (bars < 2; register span < 15 semitones; empty, unsorted or overlapping supplied lead) and `bass_interaction.unknown_strategy`.
- **FR-010**: 118 baseline fingerprints and earlier round-2 fixtures unchanged; catalog 202 -> 208; core stays Qt-free.

### Key Entities

- **Guide lead**: deterministic beat-wise chord-tone line used as the reference melody for the contrary bass.
- **Bass note**: onset, duration, pitch, velocity on the half-beat grid.

## Success Criteria *(mandatory)*

- **SC-001**: For 6 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 15-semitone register, and 4/4 without harmony) every generic rule (span, register, monophony, grid, velocity) holds (100%).
- **SC-002**: Each strategy's structural property holds over the same matrix (100%) with at least 2 distinct outputs per 5 seeds, and fails for each of the other 5 strategies and for the existing `bass_walking`, `bass_pedal`, `bass_syncopated`, `bass_root_fifth` and `tresillo_bass` on at least one seed and context.
- **SC-003**: The contrary property holds for at least three independently written leads supplied directly; the guide lead equals an independent re-derivation.
- **SC-004**: Typed failures for every impossible input (100%); catalog 202 -> 208 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- Bass idioms (anticipation, chromatic approach, pedal point, call and response) are general practice concepts; all lines are produced by the original rules above, no transcribed or copied bass line or artist style is used.
- Without a lead track in the strategy input, the contrary bass uses the documented guide lead; a direct interface accepts any lead.
- Non-goals: slap/ghost articulations, timing feel (MG-232), multi-chord-per-bar harmonic rhythm beyond reading the chord at each onset, MIDI CC.
