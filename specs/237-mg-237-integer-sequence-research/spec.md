# Feature Specification: MG-237 Integer sequence research

**Feature Branch**: `worktree-agent-ab34fa5a0a9654c76` (spec directory `237-mg-237-integer-sequence-research`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-237 Integer sequence research: Implement prime-gap, Golomb, van der Corput, Beatty, Stern-Brocot and Rudin-Shapiro mappings within musical constraints. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six bounded strategies with known reference sequences. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. Not a blocker but recorded: OEIS content is CC BY-SA 4.0 (register S064); no OEIS page was fetched in this session and no OEIS text is copied.

- Q: How are the "known reference sequences" established without copying OEIS tables? → A: Each sequence is computed from its mathematical definition; tests compare it with a short prefix written by hand from the definition (A-number cited for identification) and with an independent construction over 300-4096 terms. No OEIS text, table or b-file is copied or bundled.
- Q: What keeps each strategy "bounded"? → A: Half-beat grid, at most two notes per step, pitches inside the register, sequence indices below a few thousand, prime-gap IOIs capped at 8 half beats, Stern-Brocot pairs capped at 6, Golomb and Rudin-Shapiro wrapped within the register's scale positions.
- Q: How does the seed vary the output while keeping the reference sequence recoverable? → A: The seed picks a start index (prime gaps < 32, Golomb 1..16, Stern-Brocot: start position in the finite pair list, Rudin-Shapiro < 64), the base/rate (van der Corput: base 2 or 3, r 1 or 2), the Beatty constant (sqrt 2 or phi) and chord-tone start ranks; the tests search these small ranges to recover the mapping.
- Q: How are the new strategies kept distinct from existing sequence strategies built on the same sequences? → A: Each maps its sequence to a different musical dimension (prime_degrees uses primes for pitch, golomb_durations for durations, van_der_corput_melody, stern_diatomic_melody for pitch, rudin_shapiro_accents for velocity); the matrix test (FR-010) shows each new property fails for those strategies.
- Q: Are context chords, locks or the network involved? → A: Chords are only read (locked chords unchanged); no other track is touched; nothing is fetched (no OEIS lookup).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Trustworthy sequences (Priority: P1)

A composer exploring mathematical material wants to be sure that a strategy named after a sequence really uses that
sequence. Each sequence is exposed, matches a short hand-written prefix taken from its definition (identified by its
OEIS A-number) and an independent construction over hundreds of terms.

**Why this priority**: "Known reference sequences" is the acceptance; a wrong sequence would make the strategy name false.

**Independent Test**: Sequence values compared with hand-written prefixes and with independent constructions.

**Acceptance Scenarios**:

1. **Given** the six sequence functions, **When** compared with prefixes written from the definitions (prime gaps A001223, Golomb A001462, van der Corput base 2, Beatty floor(n sqrt 2) A001951 and floor(n phi) A000201, Stern's diatomic A002487, Rudin-Shapiro A020985), **Then** all terms match.
2. **Given** independent constructions (trial division; self-describing Golomb; floating digit expansion; long-double Beatty; memoised Stern recursion; Rudin-Shapiro recursion), **When** compared over 300-4096 terms, **Then** all terms match, and the phi Beatty sequence and its complement partition the integers 1..3000 (Rayleigh).

### User Story 2 - Bounded musical mappings (Priority: P1)

The composer wants each sequence mapped to one clear musical dimension, inside the register and the span, with the
mapping recoverable from the notes.

**Acceptance Scenarios**:

1. **Given** the prime-gap rhythm, **When** it runs, **Then** consecutive inter-onset times in half beats equal min(gap, 8) for consecutive prime gaps from a seeded start index below 32, notes are legato, and pitches cycle upward through the current chord tones.
2. **Given** the Golomb staircase, **When** it runs, **Then** eighth notes (half beats) follow scale pitch index (a(n) - 1) mod (number of scale pitches in the register) for consecutive n from a seeded start in 1..16.
3. **Given** the van der Corput fill, **When** it runs, **Then** bar b sounds exactly the first min(N, 2 + r b) distinct grid positions floor(v_n N) (base 2 or 3, r in {1, 2}, seeded), each at the chord tone with index floor(v_n x chord-tone count).
4. **Given** the Beatty hocket, **When** it runs, **Then** every half-beat step has one note, and the steps (1-based) taken by the lower register are exactly a Beatty sequence floor(n sqrt 2) or floor(n phi), the upper register taking its complement.
5. **Given** the Stern-Brocot polyrhythm, **When** it runs, **Then** bar b holds p evenly spaced lower notes against q evenly spaced upper notes, where (p, q) walks, cyclically from a seeded start, the list of Calkin-Wilf pairs (s(n), s(n + 1)) with both terms <= 6 in order of n (all such pairs occur for n < 64, so the list is finite and the walk wraps).
6. **Given** the Rudin-Shapiro walk, **When** it runs, **Then** eighth notes move one scale position up or down (wrapping within the register) as r(n0 + k) is +1 or -1, for a seeded n0 below 64.

### User Story 3 - Explicit failures, licence, history (Priority: P1)

1. **Given** fewer than two bars or a register narrower than 12 semitones, **When** any strategy runs, **Then** it fails with `integer_sequence.infeasible`; an unknown id fails with `integer_sequence.unknown_strategy`.
2. **Given** the provenance of each strategy, **Then** it cites the sequence and states that no OEIS data is bundled (OEIS content is CC BY-SA 4.0; register S064).
3. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier round-2 fixtures are unchanged and the catalog grows from 220 to 226.

### Edge Cases

- Grid: half a beat (an eighth in 4/4 and 3/4, a sixteenth in 6/8); N = steps per bar.
- Zones (Beatty, Stern-Brocot): lower [low, mid), upper [mid, high], mid = low + floor((high - low) / 2); each zone of at least 6 semitones holds a tone of any triad (the largest gap between consecutive triad tones is 6 semitones, so at most 5 consecutive pitches miss the chord, diminished triads included); for sparser chord sets (e.g. a two-note chord) that leave a zone empty, the register's chord tone nearest the zone is used instead (the zone properties are then not claimed).
- The last prime-gap note is cut at the span end.
- Without harmony the chord is the key's tonic triad.
- Context chords (locked or not) are only read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose the six sequences computed from their definitions with exact integer arithmetic (Beatty via integer square roots).
- **FR-002 `is_prime_gap_rhythm`** .. **FR-007 `is_rudin_shapiro_walk`**: as in User Story 2, scenarios 1-6.
- **FR-008 (common)**: category `sequence`, role Lead, version 1; notes inside span and register, onsets on the lattice bar / lcm(60, N) (N = half-beat steps per bar), velocity 1-127, distinct pitches per onset; bounded output (at most 2 notes per half-beat step); deterministic per seed.
- **FR-009**: Typed errors `integer_sequence.infeasible` (bars < 2; high - low < 12) and `integer_sequence.unknown_strategy`.
- **FR-010**: Each strategy's mapping property fails for the other five and for `prime_degrees`, `golomb_durations`, `van_der_corput_melody`, `stern_diatomic_melody`, `rudin_shapiro_accents`, `polyrhythm_layers` and `hocket` on at least one seed and context.
- **FR-011**: 118 baseline fingerprints and earlier fixtures unchanged; catalog 220 -> 226; core stays Qt-free; no OEIS data file bundled.

### Key Entities

- **Sequence**: function n -> value, with A-number, definition and musical role (meaningful vs arbitrary, see research.md).

## Success Criteria *(mandatory)*

- **SC-001**: All six sequences match hand-written prefixes and independent constructions (100%).
- **SC-002**: For 6 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) the generic rules and each mapping property hold (100%) with at least 2 distinct outputs per 5 seeds, and FR-010 holds.
- **SC-003**: Typed failures (100%); catalog 220 -> 226 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- OEIS entries are cited by A-number for identification; their CC BY-SA text and b-files are not copied; prefixes in tests are written from the definitions.
- Musical meaning is limited and stated per sequence in research.md (some mappings are arbitrary by design); no aesthetic claim is made.
- Non-goals: user-selectable sequence parameters, sequences beyond the six named, OEIS lookup or any network access.
