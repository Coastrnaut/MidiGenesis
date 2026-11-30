# Feature Specification: MG-242 Spectral and acoustic mappings

**Feature Branch**: `worktree-agent-a34c28bbf27cd9294` (spec directory `242-mg-242-spectral-and-acoustic-mappings`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-242 Spectral and acoustic mappings: Implement harmonic partial ranking, inharmonic partial mapping, modal vibration contours, interference rhythms and beat-frequency accents. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five strategies with controlled pitch quantization. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker was found.

- Q: What exactly is the quantization rule and its tolerance? → A: A frequency f maps to the real note number m = 69 + 12 log2(f / 440); its quantized note is floor(m + 1/2) (nearest note, exact halves round up) and its error is 100 (m - note) cents. Partial-derived strategies admit a partial only when |error| <= 30 cents (so the controlled bound is 30 cents, tighter than the 50 cents of plain rounding). The modal contour quantizes a real displacement to a scale position with round-half-away-from-zero.
- Q: Which chord is read, and which note is "nearest the register middle"? → A: Partial and modal strategies read the chord sounding at the bar's downbeat; interference and beat strategies read the chord at each note's onset. The root is the chord's first pitch class (the key's tonic without harmony). "Nearest the register middle" = the in-register note with that pitch class minimising |note - (low + high) / 2|, ties to the lower note.
- Q: How is time measured for the beat phase? → A: In seconds from the tempo at each step: a step of h ticks lasts h / ppq x 60 / bpm seconds; phi advances by beat frequency x step seconds after each note, so velocities are exact functions of tempo, pitch and detuning.
- Q: Which choices are seeded, and how often? → A: Per run: the stiffness B, the period pair, the detuning c and the initial phase. Per bar: the prefix length c of the ranking (3 .. min(8, admissible count)), the sweep start of the stiff-string bar and the mode number of the modal bar. Nothing else is random.
- Q: Which sources back the physics, and is any audio used? → A: Equal temperament with A4 = 440 Hz is the convention used throughout the project; the stiff-string partial formula is cited to Fletcher (1964) and the ideal-string modes and beats to Fletcher and Rossing (1998), both verified as bibliographic records and added to the register. No recording, audio analysis or listening is used.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Exact acoustic reference computations (Priority: P1)

A composer wants spectral strategies whose physics is stated exactly and checkable: the equal-tempered frequency of
a note, the nearest equal-tempered note of a frequency with its error in cents, ideal harmonic partials, stiff-string
(inharmonic) partials, ideal-string mode shapes and the beat frequency of two close tones. Nothing is analysed from
recordings; every value is computed from a published formula.

**Why this priority**: Every strategy name would be false if the underlying acoustic computations were wrong; they are the foundation of "controlled pitch quantization".

**Independent Test**: The computations are compared with independently written reference computations and known constants without generating music.

**Acceptance Scenarios**:

1. **Given** note 69, **When** its frequency is computed, **Then** it is 440 Hz; each semitone multiplies the frequency by the twelfth root of two; note 60 is 261.6256 Hz (to 4 decimals).
2. **Given** any frequency, **When** it is quantized, **Then** the result is the nearest equal-tempered note and the reported error is within -50 .. +50 cents; the third harmonic of any note lies 1901.955 cents above it (19 semitones + 1.955 cents).
3. **Given** a stiffness coefficient B, **When** stiff-string partial n is computed, **Then** it equals n times the fundamental times the square root of (1 + B n^2), and equals the harmonic partial when B = 0.
4. **Given** two tones whose frequencies differ, **When** the beat frequency is computed, **Then** it equals their absolute frequency difference.

### User Story 2 - Five spectral and acoustic strategies (Priority: P1)

The composer wants five strategies whose notes obey an exact rule derived from those computations, for every seed.

**Acceptance Scenarios** (h = half a beat; N = half beats per bar; scale positions = the key's scale pitches inside the register, ascending; "admissible partials" of a bar = partials 1..64 of the bar's virtual fundamental whose nearest equal-tempered note lies inside the register with an error of at most 30 cents, keeping the lowest partial number for each note, ordered by partial number):

1. **Given** `sa_partial_ranking`, **When** it runs, **Then** each bar plays one note per half beat cycling through the first c admissible partials in rank order (amplitude 1/n, strongest first) for some 3 <= c <= 8, with velocity 40 + round(80 x n_first / n).
2. **Given** `sa_inharmonic_partials`, **When** it runs, **Then** for one stiffness B from the fixture {0.0004, 0.0008, 0.0016}, each bar plays one note per half beat sweeping cyclically upward through all admissible stiff-string partials (starting at a seeded position), velocity 84 at the lowest partial and 70 otherwise.
3. **Given** `sa_modal_contour`, **When** it runs, **Then** each bar's note j (one per half beat) sits at scale position mid + round(A x sin(n pi x_j) x cos(2 pi (b + 1/2) / 8)), with x_j = (j + 1/2) / N, mode n in {1, 2, 3} per bar, mid = floor((P - 1) / 2), A = min(mid, P - 1 - mid), and velocity 50 + round(60 x |sin(n pi x_j) x cos(...)|).
4. **Given** `sa_interference_rhythm`, **When** it runs, **Then** for one period pair (a, b) from the fixture {(2,3), (3,4), (3,5), (2,5), (4,5)} the onsets are exactly the half-beat steps divisible by a or by b, notes are legato and cover the span, coincidences sound the chord root (velocity 110), a-only onsets the chord's second pitch class (80), b-only onsets its third pitch class (72), each nearest the register middle.
5. **Given** `sa_beat_accents`, **When** it runs, **Then** one note per half beat sounds the chord root nearest the register middle and its velocity is 30 + round(90 x |cos(pi phi)|), where phi starts at a seeded value in {0, 1/4, 1/2, 3/4} and advances by the beat frequency of the note and its copy detuned by c cents (c in {3, 5, 8}) times the step's duration in seconds.

### User Story 3 - Explicit failures, provenance, history (Priority: P1)

1. **Given** fewer than two bars, a register narrower than 12 semitones, more than 8192 half-beat steps, a register too low for a virtual fundamental two octaves below it, or too few admissible partials, **When** a strategy runs, **Then** it fails with a typed error; an unknown id fails with a typed error.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged and the catalog grows from 247 to 252.

### Edge Cases

- Grid: half a beat (an eighth in 4/4 and 3/4, a sixteenth in 6/8).
- Without harmony the chord is the key's tonic triad and the virtual fundamental is the tonic.
- In a 12-semitone register a bar may have only three admissible harmonic partials (c is then 3) and two stiff-string partials.
- The last interference note may be cut at the span end.
- Two partials whose nearest notes coincide count once (the lower partial number is kept).
- A register whose lowest note is below 24 + the root's pitch class has no virtual fundamental: `spectral.infeasible`.
- Context chords (locked or not) are only read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose the acoustic computations: note frequency (A4 = 440 Hz, 12-tone equal temperament), nearest-note quantization with error in cents, harmonic and stiff-string partial frequencies, ideal-string mode shape, beat frequency, admissible partial lists and the fixture sets.
- **FR-002 `sa_partial_ranking`** .. **FR-006 `sa_beat_accents`**: as in User Story 2, scenarios 1-5.
- **FR-007 (common)**: category `spectral`, role Lead, version 1; monophonic, inside span and register, on the half-beat grid, velocity 1-127; deterministic per seed; at most 8192 steps and 64 partials per bar.
- **FR-008**: Typed errors `spectral.infeasible`, `spectral.budget`, `spectral.unknown_strategy`.
- **FR-009**: Each strategy's property fails for the other four and for `harmonic_series_melody`, `shepard_ascent`, `rg_cross_rhythm`, `polyrhythm_layers`, `fourier_contour` and `contour_wave` on at least one seed and context.
- **FR-010**: Pitch quantization is controlled: every partial-derived note is within 30 cents of its partial; no audio is analysed; 118 baseline fingerprints and earlier fixtures unchanged; catalog 247 -> 252; the core stays free of the UI toolkit; no network.

### Key Entities

- **Virtual fundamental**: the largest note with the bar's chord-root pitch class at least two octaves below the register's lowest note.
- **Admissible partial**: partial number, frequency, nearest note, error in cents.
- **Fixtures**: stiffness set, period pairs, detuning set, initial phases.

## Success Criteria *(mandatory)*

- **SC-001**: All reference computations agree with the independent references (to 1e-9 relative, or exact where integral) (100%).
- **SC-002**: For 5 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) the generic rules and each property hold (100%) with at least 2 distinct outputs per 5 seeds, and FR-009 holds.
- **SC-003**: Typed failures (100%); catalog 247 -> 252 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- Physics is idealised and stated: equal temperament with A4 = 440 Hz; ideal harmonic spectrum with amplitudes 1/n used only for ranking and velocity; the stiff-string partial formula; ideal fixed-fixed string mode shapes; the beat of two equal-amplitude sinusoids. No claim is made about any real instrument or perception.
- Non-goals: audio analysis, microtonal output (pitch bend), user-editable fixtures, any network access.
