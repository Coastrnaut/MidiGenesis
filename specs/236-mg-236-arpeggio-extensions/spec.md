# Feature Specification: MG-236 Arpeggio extensions

**Feature Branch**: `worktree-agent-ab34fa5a0a9654c76` (spec directory `236-mg-236-arpeggio-extensions`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-236 Arpeggio extensions: Implement pendulum with skipped endpoints, alternating inversion, rhythmic masking, register exchange, interleaved chord sets and phase-shifted arpeggiation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six distinct strategies with order/duration tests. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker (no rights, credentials, spend or network involved).

- Q: What does "skipped endpoints" mean for the pendulum? -> A: On every other turn the pendulum turns one position short of the ladder end (n-2 instead of n-1 at the top, 1 instead of 0 at the bottom), so top turns alternate n-1, n-2 and bottom turns alternate 0, 1; plain up-down (always turning at the ends) fails this property.
- Q: How is "semantic distinctness" demonstrated beyond distinct fixture hashes? -> A: Two ways (FR-008): an exact order/duration property per strategy that fails for every other arpeggio strategy (including all eight `arp_*`), and an order-aware descriptor whose cosine similarity to every other arpeggio strategy is below the audit's 0.98 threshold on the catalog fixture. If a pair cannot be separated by the descriptor, that is recorded honestly rather than the threshold being moved.
- Q: May the alternating inversion leave the two-octave ladder? -> A: Yes; its cycles start in the ladder's lower octave, or (seeded, only when high - low >= 33) its upper octave, so the cycle top may reach low + 32; every note stays inside the register.
- Q: Which chord does the interleaved strategy's odd step use in the last bar? -> A: The first bar's chord (the progression is treated as cyclic); without harmony both sets are the tonic triad.
- Q: Are context chords or other tracks affected? -> A: No; chords are only read (locked chords unchanged) and no other track is read or written.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Arpeggios that differ in order, not just in hash (Priority: P1)

A producer browsing arpeggio strategies wants each one to be audibly and structurally different. The round-1 audit
(docs/benchmarks/round1-audit.md) found 40 near-duplicate arpeggio pairs because the existing patterns differ mainly
in note order and its profiles ignore order. Each new strategy must therefore have an order or duration rule that no
other arpeggio strategy satisfies, and an order-aware profile that is not near-identical to any other.

**Why this priority**: The acceptance names order/duration tests; distinctness is the reason for the feature.

**Independent Test**: For each strategy, its order/duration property (read from notes and context) holds over seeds
and metres and fails for the other five and for all eight existing `arp_*` strategies; an order-aware descriptor has
cosine similarity below 0.98 (the audit's near-duplicate threshold) to every other arpeggio strategy.

**Acceptance Scenarios**:

1. **Given** the pendulum with skipped endpoints, **When** it runs, **Then** every note moves exactly one position along the two-octave chord ladder, and its turning points alternate between the top position and the one below it at the top, and between the bottom position and the one above it at the bottom.
2. **Given** the alternating inversion, **When** it runs, **Then** from each barline the notes form cycles of one chord's tones in strictly ascending close position (span under an octave), the cycles alternating between root position and one fixed inversion.
3. **Given** the rhythmic masking, **When** it runs, **Then** onsets follow one 8-step mask (4-6 onsets, the first step always sounding) repeated through the span, each note lasts until the next onset, and successive notes ascend one ladder position at a time (wrapping).
4. **Given** the register exchange, **When** it runs, **Then** notes alternate low and high register on every step, and in each group of four steps the two pitch classes of the first two steps swap registers in the next two.
5. **Given** the interleaved chord sets, **When** it runs, **Then** even steps ascend through the current chord's tones in the low register and odd steps ascend through the next bar's chord tones in the high register.
6. **Given** the phase-shifted arpeggiation, **When** it runs, **Then** each step has one low and one high chord tone, the low line repeats one permutation of the chord's ranks, and in bar b the high line plays the same permutation shifted by b positions.

### User Story 2 - Explicit failures and preserved history (Priority: P1)

1. **Given** fewer than two bars, or a register narrower than 24 semitones, **When** any strategy runs, **Then** it fails with `arpeggio_ext.infeasible`; an unknown id at the pattern interface fails with `arpeggio_ext.unknown_strategy`.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier round-2 fixtures are unchanged and the catalog grows from 214 to 220.

### Edge Cases

- Step: a sixteenth (beat / 4) in simple metres, beat / 2 in compound metres (6, 9 or 12 over 8); 16, 12 and 12 steps per bar in 4/4, 3/4 and 6/8.
- Ladder: chord tones in [low, low + 23]; low register [low, low + 11]; high register [low + 12, low + 23].
- Without harmony, the chord is the key's tonic triad; the next chord of the last bar is the first bar's chord.
- A bar length that is not a multiple of the chord size ends with a partial cycle (alternating inversion).
- The rhythmic mask repeats on the global step index from the span start (it does not restart at barlines).
- Chords of different sizes: the pendulum index is clamped to the current ladder; ranks are taken modulo the current register list size.
- Context chords (locked or not) are only read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (common)**: Six strategies, category `arpeggio`, role Arpeggio, version 1; notes inside span and register, on the step grid, velocity 1-127, chord tones of the chord at the onset (interleaved odd steps: of the next bar's chord); deterministic per seed.
- **FR-002 `ax_pendulum_skip`**: one note per step, duration 3/4 step; ladder index moves by exactly 1 each step; the top turning point alternates n-1, n-2 and the bottom alternates 0, 1 (which comes first is seeded); start index seeded in 1..n-3.
- **FR-003 `ax_alternating_inversion`**: one note per step, duration one step; from each barline cycles of m = chord size notes; even cycles root position, odd cycles one seeded inversion (1st or 2nd) kept for the whole span; each cycle strictly ascending close position (span < 12), starting in the ladder's lower octave or, seeded and only when high - low >= 33, its upper octave.
- **FR-004 `ax_rhythmic_mask`**: seeded 8-step mask with step 0 sounding and 4-6 sounding steps; sounding steps ascend the ladder one position at a time from a seeded start (wrapping); each note lasts until the next onset (the last to the span end).
- **FR-005 `ax_register_exchange`**: one note per step, duration one step; in each group of four steps: low a, high b, low b, high a, for seeded distinct chord pitch classes a, b.
- **FR-006 `ax_interleaved_sets`**: one note per step, duration one step; even steps ascend (wrapping) the low-register tones of the current chord, odd steps ascend the high-register tones of the next bar's chord; seeded start positions.
- **FR-007 `ax_phase_shift`**: two notes per step (one per register), duration half a step; seeded permutation P of the low-register chord ranks; low rank P[k mod m], high rank P[(k + b) mod m] in bar b.
- **FR-008 (distinctness)**: each FR-002..FR-007 property fails for the other five and for `arp_up`, `arp_down`, `arp_updown`, `arp_downup`, `arp_converge`, `arp_diverge`, `arp_random`, `arp_evolving`; on the catalog fixture, the order-aware descriptor (signed interval classes, direction-run lengths, inter-onset steps, notes per onset; blocks normalised) has cosine < 0.98 to each of those strategies and to each other new strategy.
- **FR-009**: Typed errors `arpeggio_ext.infeasible` (bars < 2; high - low < 24) and `arpeggio_ext.unknown_strategy`.
- **FR-010**: 118 baseline fingerprints and earlier round-2 fixtures unchanged; catalog 214 -> 220; core stays Qt-free.

### Key Entities

- **Ladder**: sorted chord tones in [low, low + 23]; rank = position in the ladder or register list.
- **Mask**: 8 booleans; **Permutation**: order of chord ranks.

## Success Criteria *(mandatory)*

- **SC-001**: For 6 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 24-semitone register, 4/4 without harmony) generic rules and each order/duration property hold (100%), with at least 2 distinct outputs per 5 seeds.
- **SC-002**: The distinctness matrix and the order-aware profile separation of FR-008 hold (100%).
- **SC-003**: Typed failures (100%); catalog 214 -> 220 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- "Skipped endpoints" means the pendulum skips each endpoint on every other turn (alternately reaching and turning one position short), giving a breathing amplitude; this is a documented interpretation.
- Phase shifting here is a per-bar rotation of a chord-rank permutation; no pattern from any piece is reproduced (S058 is cited for the generic beat-class rotation idea only).
- Non-goals: gate/swing parameters, latch/hold arpeggiator modes, octave-range parameters, MIDI clock sync.
