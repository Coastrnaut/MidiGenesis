# Feature Specification: MG-246 Orchestration textures

**Feature Branch**: `worktree-agent-a5ee0473a15c13ba4` (spec directory `246-mg-246-orchestration-textures`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-246 Orchestration textures: Implement register partition, timbral handoff, octave doubling, antiphonal sections, sparse-to-dense layering and melody foregrounding. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six strategies with range, density and role tests. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker was found.

- Q: How are pitches chosen inside a band or choir? → A: Seeded and uniform among the band's chord tones (chord at the note's onset; tonic triad without harmony); when the band holds no chord tone, uniform among the band's scale pitches. Moving lines (register-partition top layer, sparse-to-dense layers 2-3, octave-doubling upper line, handoff line, foreground melody) take a seeded step of -1, 0 or +1 rank (handoff: -2..+2), reflected at the band edges.
- Q: Which velocities mark the layers that are not identified by velocity in the properties? → A: Register partition 72 / 80 / 92 (bands 0 / 1 / 2); sparse-to-dense 70 / 78 / 86 / 94 (layers 0-3); antiphonal upper choir 92, lower choir 76. These are declared constants, not perceptual balance claims.
- Q: Which role and register does the catalog use? → A: Role Strings (catalog fixture register 48-84); every strategy works in any register of at least 12 semitones; no instrument range is imposed here (instrument ranges belong to MG-247).
- Q: In which order are seeded choices drawn? → A: Strategy-level choices first (antiphonal segment length g), then per bar in time order, layer by layer from the lowest band; within a time point the lower layer draws first. Outputs are sorted by (start, pitch).
- Q: How is the foreground melody kept above the background? → A: Melody pitches are scale pitches >= s0 + 5 (s0 = lowest scale pitch of the register); each beat's background note is the highest chord tone (else scale pitch) in [s0, m - 3], m = lowest melody pitch sounding in that beat; s0 always qualifies, so no failure path exists for registers of at least 12 semitones.

## User Scenarios & Testing *(mandatory)*

Common terms: the span is `bars` bars from the start bar; h = half a beat; N = half beats per bar; the register
[low, high] holds P scale pitches, numbered by rank 0..P-1 from the lowest. A **band** i of B splits the ranks into
contiguous groups: ranks floor(i P / B) .. floor((i + 1) P / B) - 1. Every strategy writes one note list in which the
textural **roles** (layers, choirs, foreground, background) are identified only by register band, rhythm and
velocity, so every role can be read back from the notes.

### User Story 1 - Layered register textures (Priority: P1)

An arranger wants a texture whose layers occupy separate registers and move at separate rates, so that each layer's
role (sustained foundation, beat-level harmony, moving line) is audible and checkable.

**Why this priority**: Register partition is the basic stratified texture; the other layering strategies build on it.

**Independent Test**: Read each note's band and rhythm from the notes and check the layer rules exactly.

**Acceptance Scenarios**:

1. **Given** `ot_register_partition`, **When** it runs, **Then** with B = 3 bands every note lies in exactly the band of its layer: band 0 notes start on bar lines and last one bar (one per bar), band 1 notes start on beats and last one beat (one per beat), band 2 notes start on half beats and last h (one per half beat); every bar therefore has exactly 1, beats-per-bar and N notes in bands 0, 1 and 2.
2. **Given** `ot_sparse_to_dense`, **When** it runs over K >= 4 bars, **Then** with B = 4 bands and section s(b) = floor(4 b / K), bar b sounds exactly the layers 0..s(b) (layer k in band k; layer 0 one bar-long note per bar, layer 1 one note per beat, layers 2 and 3 one note per half beat), so the set of sounding bands grows by one per section and the per-bar onset count never decreases.

### User Story 2 - Doubling, handoff and antiphony (Priority: P1)

An arranger wants the classic ways of distributing a line or block between groups: doubling it at the octave, passing
it from one colour to another, and alternating two choirs.

**Independent Test**: Each property is an exact equality on pitches, onsets, durations and velocities.

**Acceptance Scenarios**:

1. **Given** `ot_octave_doubling`, **Then** every onset carries exactly two notes with the same start and duration, pitches p and p - 12, the upper at velocity 96 and the lower at velocity 80; the onsets follow each other legato and cover the span; each beat holds one beat-long onset or two half-beat onsets (seeded).
2. **Given** `ot_timbral_handoff`, **Then** the line is monophonic with one onset per half beat; bars alternate two declared colours (even bars velocity 96 and duration h, odd bars velocity 64 and duration h / 2); the first note of every bar after the first has the pitch of the last note of the previous bar (the handoff note); consecutive notes inside a bar move by at most two ranks.
3. **Given** `ot_antiphonal`, **Then** with a seeded segment length g in {1, 2} bars, bar b is sounded only by the upper choir (ranks floor(P / 2)..P-1) when floor(b / g) is even and only by the lower choir (ranks 0..floor(P / 2) - 1) otherwise; every beat carries exactly two notes of distinct pitch lasting one beat.

### User Story 3 - Melody foregrounding (Priority: P1)

An arranger wants the melody kept in front: it is always the highest sounding part, clearly louder than the
accompaniment, and never crowded by an accompaniment note within a minor third below it.

**Acceptance Scenarios**:

1. **Given** `ot_melody_foreground`, **Then** the notes at velocity 100 (foreground) form a monophonic legato line covering the span on the half-beat grid; all other notes (background) have velocity 60, one per beat, lasting one beat; every background note is at least 3 semitones below every foreground note it overlaps; the velocity gap is 40 (>= 20).

### User Story 4 - Explicit failures, provenance, history (Priority: P1)

1. **Given** a register narrower than 12 semitones, a meter with fewer than 2 beats per bar, fewer than 4 bars for `ot_sparse_to_dense`, or no scale pitch in [low + 12, high] for `ot_octave_doubling`, **When** a strategy runs, **Then** it fails with `orch.infeasible`; more than 8192 half-beat steps fail with `orch.budget`; an unknown id fails with `orch.unknown_strategy`.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged and six ids are appended (268 -> 274 on this branch).

### Edge Cases

- In a 12-semitone register (P about 8) bands hold two or three ranks; every layer still has at least one rank.
- Without harmony, chord-tone preferences use the key's tonic triad; context chords (locked or not) are only read.
- When no chord tone lies in a band, the band's scale pitches are used (documented fallback, never an error).
- The melody-foreground line stays at least 5 semitones above the lowest scale pitch of the register so a background pitch at least 3 semitones below it always exists.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose band arithmetic (band of a rank for P and B) and the six strategies' entry point.
- **FR-002 `ot_register_partition`** .. **FR-007 `ot_melody_foreground`**: as in User Stories 1-3.
- **FR-008 (common)**: category `orchestration`, role Strings, version 1, no parameters; all notes inside the span and the register, diatonic, velocity 1..127, deterministic per seed, work bounded by bars x N with at most 8192 half-beat steps.
- **FR-009**: Typed errors `orch.infeasible`, `orch.budget`, `orch.unknown_strategy`.
- **FR-010**: Each strategy's property fails for the other five and for the named existing strategies `comp_block`, `pad_voice_led`, `vl_spacing_targets`, `cpx_second_species`, `canon_at_octave` and `at_waltz` on at least one seed and context.
- **FR-011**: 118 baseline fingerprints and earlier fixtures unchanged; ids appended; core free of the UI toolkit; no network; no imitation of named works or performers.

### Key Entities

- **Band**: contiguous rank group of the register.
- **Layer / choir / foreground / background**: a role read from band, rhythm and velocity.

## Success Criteria *(mandatory)*

- **SC-001**: For 6 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) the generic rules and each role property hold (100%), with at least 2 distinct outputs per 5 seeds.
- **SC-002**: FR-010 holds for every strategy against every comparator.
- **SC-003**: Typed failures 100%; catalog grows by six without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- In a single note list, "timbre" and "choir" are represented by declared register bands, velocities and durations; assigning real instruments is left to the arrangement layer.
- Orchestration principles are general practice (stratification, doubling, antiphony, layering, foregrounding; cf. existing register sources S060, S061); no named work or performer is imitated and no pattern is copied.
- Non-goals: instrument-specific ranges (MG-247), multi-track output, mixing or audio, perceptual claims.
