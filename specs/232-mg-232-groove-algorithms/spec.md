# Feature Specification: MG-232 Groove algorithms

**Feature Branch**: `worktree-agent-acb49a479a9201542` (spec directory `232-mg-232-groove-algorithms`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-232 Groove algorithms: Implement accent redistribution, correlated timing deviations, laid-back bass, push-pull ensemble, swing ratio curve and ghost-note variation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six distinct approaches; zero amount identity and bounded timing. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default, not an owner approval. No genuine blockers.

- Q: Which pitches does the reference pattern use? → A: With mid = (low + high) / 2: layer 0 the chord root (tonic without harmony) nearest mid - 7 inside [mid - 12, mid - 1]; layer 1 cycles the chord's tones bottom-up (root, third, fifth, ...) pulse by pulse inside [mid, mid + 11]. Chord tones outside the key fall back to the nearest scale pitch.
- Q: How are signature properties read from notes alone? → A: Offset of a note = its onset minus the nearest pulse-grid point counted from the span start (ties go to the earlier point); layer = register half (below mid is layer 0); ghost = velocity <= 40. Comparable existing strategies are read the same way.
- Q: What counts as "correlated" timing in the acceptance test? → A: Over the sequence of distinct onsets, at least half the offsets are non-zero, all are within +-B, notes sharing an onset share the offset, and the lag-1 autocorrelation of the offsets is at least 0.4 (the generator uses 0.9).
- Q: How is the push-pull defined when the first notes cannot move earlier than the span start? → A: They are clamped to the span start; the push-pull property ignores notes whose grid point is the span start, and requires within every bar one common non-zero offset per layer with opposite signs, alternating sign between consecutive bars.
- Q: Which pulse becomes the accent target and how is "loudest off-beat" checked? → A: A seeded odd pulse of each bar (an off-beat); at the default amount 0.6 the target reaches 100 and the downbeat drops to 88, so the bar's strictly loudest layer-1 note is the off-beat target; the property is checked at the default amount only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Feel transformations with an amount control (Priority: P1)

A producer has a strict, quantised two-layer pattern (bass on the beats, chord tones on every half beat) and
wants it to feel played: accents moved off the beat, a drifting but coherent timing, a bass that sits behind
the beat, an ensemble that alternately pushes and pulls, swing that grows over the phrase, or varied ghost
notes. Each approach has an amount from 0 to 1; at 0 nothing changes, and no amount ever moves a note further
than a fixed bound.

**Why this priority**: The whole feature; the six approaches share the amount and the bound.

**Independent Test**: For each approach, amount 0 returns the reference pattern unchanged; for amounts 0.25,
0.6 and 1, every original note keeps its pitch and duration and moves by at most the bound; each approach's
signature property holds at the default amount and fails for the other approaches and for the existing
swung riff and drum strategies.

**Acceptance Scenarios**:

1. **Given** any approach and amount 0, **When** it runs, **Then** the output equals the reference pattern note for note.
2. **Given** amount a, **When** any approach runs, **Then** every original note moves by at most floor(a x pulse / 3) ticks, stays inside the span and keeps its pitch and duration; notes of one layer never overlap.
3. **Given** the laid-back bass, **When** it runs, **Then** every bass note is late by the same positive amount and every upper note is exactly on the grid.
4. **Given** the swing ratio curve, **When** it runs, **Then** on-beat notes stay on the grid and off-beat notes are delayed by an amount that is zero in the first bar, never decreases from bar to bar and is positive in the last bar.

### User Story 2 - Accent and ghost variation (Priority: P1)

1. **Given** the accent redistribution at the default amount, **When** it runs, **Then** timing is unchanged and in every bar the loudest upper note falls on an off-beat.
2. **Given** the ghost-note variation, **When** it runs, **Then** all reference notes are unchanged and quiet notes (velocity at most 40) are added half a pulse before beats, with at least two different ghost placements across bars.

### User Story 3 - Explicit failures (Priority: P2)

1. **Given** fewer than two bars or a register narrower than 24 semitones, **When** any strategy runs, **Then** it fails with `groove.infeasible`.
2. **Given** an amount outside [0, 1] in the groove interface, **Then** the error is `groove.invalid_amount`; an unknown id gives `groove.unknown_strategy`; the registry rejects an out-of-range `amount` parameter.

### Edge Cases

- A note pushed earlier than the span start is clamped to the span start (the bound still holds).
- 3/4 and 6/8: the pulse is half a beat (eighths, sixteenths); "on-beat" means a multiple of the beat from the span start.
- Notes not on the pulse grid (arbitrary input to the interface) are treated as neither on- nor off-beat by the swing curve and left in place.
- Context chords are only read (never modified), including locked chords.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A reference pattern MUST be defined from the context alone: layer 0 (lower register half) the chord root on every beat, duration half a beat, velocity 96; layer 1 (upper register half) a chord tone on every pulse (half beat), duration a third of a pulse, velocity 100 on downbeats, 88 on other beats, 72 off the beat.
- **FR-002**: Every approach MUST take an amount a in [0, 1]; a = 0 returns the input unchanged (identity); for a > 0 every input note keeps pitch and duration and its onset moves by at most B = floor(a x pulse / 3) ticks, clamped into the span; notes are returned in input order with added notes after them.
- **FR-003 `gv_accent_redistribution`**: timing unchanged; per bar a seeded off-beat pulse becomes the accent target (velocity moves towards 118 by a) and the downbeat is softened (towards 80 by a); other velocities unchanged.
- **FR-004 `gv_correlated_timing`**: every distinct onset time receives an offset from a first-order autoregressive series (correlation 0.9, deviation B/2, clipped to +-B) in onset order; notes sharing an onset share the offset; velocities unchanged.
- **FR-005 `gv_laid_back_bass`**: layer 0 notes are delayed by B; layer 1 unchanged.
- **FR-006 `gv_push_pull`**: in even bars layer 1 is early by B and layer 0 late by B; in odd bars the reverse (clamping at the span start allowed).
- **FR-007 `gv_swing_curve`**: off-beat pulses (odd pulse positions within a beat) are delayed by round(B x b / (bars - 1)) in bar b; on-beat notes unchanged.
- **FR-008 `gv_ghost_variation`**: input notes unchanged; for each beat after the first, with probability a (seeded) a ghost note (velocity 32 + seeded 0..8, duration pulse / 3, pitch of the next layer-1 note) is added half a pulse before the beat; if fewer than two different bar placements result, ghosts are redrawn (bounded) and finally one ghost is added in bar 0 and two in bar 1 as a fallback when a > 0.
- **FR-009**: Six strategies render the approach applied to the reference pattern with parameter `amount` [0, 1] (default 0.6); category `groove`.
- **FR-010**: Typed errors `groove.infeasible` (bars < 2, register < 24), `groove.invalid_amount`, `groove.unknown_strategy`.
- **FR-011**: Deterministic per seed; 118 baseline fingerprints and earlier round-2 catalog fixtures unchanged; catalog 190 -> 196; core Qt-free.

### Key Entities

- **Reference pattern**: two layers of notes on the pulse grid.
- **Groove approach**: a transformation of a note list with an amount and a seeded stream.

## Success Criteria *(mandatory)*

- **SC-001**: Amount 0 identity for all 6 approaches in 4 contexts (100%).
- **SC-002**: Bounded timing for all 6 approaches at amounts 0.25, 0.6, 1.0, 5 seeds, 4 contexts (100%).
- **SC-003**: Each approach's signature property, read from the notes alone (grid offsets, velocity bands), holds at the default amount over 5 seeds x 4 contexts and fails for each of the other 5 approaches and for the existing `groove_swing_riff` and `drums_breakbeat` on at least one seed and context.
- **SC-004**: Typed failures (100%); catalog 190 -> 196 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- Provenance: groove and microtiming concepts (syncopation and groove research S020 Witek et al. 2014, S025 Janata et al. 2012; swing as a long-short ratio; ghost notes and laid-back/pushed feel as general performance practice). All parameters are original; no named commercial groove template, quantise preset or recording is used; no claim is made that the output is perceived as more groovy (no listening study).
- Non-goals: tempo changes, audio analysis, learned or extracted grooves, changes to the existing `applyGroove`/`humanize` functions.
