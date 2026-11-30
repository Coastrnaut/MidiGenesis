# Feature Specification: MG-227 Harmonic progressions

**Feature Branch**: `worktree-agent-afce6d7f0e324032b` (spec directory `227-mg-227-harmonic-progressions`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-227 Harmonic progressions: Implement circle-of-fifths, descending thirds, ascending fifths, pedal-point reharmonization, modal interchange, secondary-dominant chain, deceptive cadence and chromatic approach. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Eight distinct harmonization strategies with harmonic map tests. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default, not an owner approval. No genuine blockers.

- Q: Where do the root-motion patterns start? → A: They are computed backwards from the tonic so the last bar is the tonic: the chord in bar k (of n) sits on scale degree (tonic + step x (n - 1 - k)) mod 7, with step = +4 degrees for falling fifths, +2 for falling thirds and -4 for rising fifths.
- Q: When are seventh chords used? → A: Circle of fifths, descending thirds and ascending fifths give each non-final chord its diatonic seventh with probability 0.35 (seeded); the final tonic is a triad. Deceptive cadence: the dominant is V or V7 (50%) and the predominant ii or IV (50%), seeded. Secondary-dominant chains are always dominant sevenths. Reharmonization keeps the context chords' pitch classes.
- Q: How is a map rendered? → A: Four voices in root position through the MG-226 optimiser (minimum total movement, seeded first voicing among the best 12), velocity 80, one chord per map span. Pedal point: one bass note on the lowest pedal pitch in the register lasting the whole span, plus three upper voices (any inversion, root included) between the pedal + 1 and the top of the register. A register narrower than 12 semitones, or one the optimiser cannot voice, fails with `harmony.infeasible`.
- Q: What is the parallel mode for modal interchange and how often are chords borrowed? → A: Major (or ionian) borrows from natural minor; natural minor (or aeolian) from major; other modes from major if their third is minor, else natural minor. Each context chord is borrowed with probability `rate` (0.2..1, default 0.4) when its parallel chord differs; if none is chosen, the seed picks one eligible chord.
- Q: How do tests read the harmonic map? → A: Through a public function returning the map for a strategy id, an input and a random stream; the strategy consumes the same stream (the registry's per-id substream), so tests compare the map with the rendered notes. Cadences are classified with the existing theory cadence classifier on the roman labels.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Generate a progression by a named harmonic pattern (Priority: P1)

A composer wants a chord part built on a classic root-motion pattern: falling fifths, falling
thirds or rising fifths, a chain of secondary dominants resolving to the tonic, or phrases that end
first with a deceptive and finally with an authentic cadence. They pick the pattern and receive a
voiced chord part whose harmony follows it exactly in the current key and metre.

**Why this priority**: Five of the eight strategies generate harmony from the key alone; they are usable without any existing progression.

**Independent Test**: For each pattern, the harmonic map (chord per time span with root, pitch classes and bass) obeys the pattern's root-motion or cadence rule, and the voiced notes sound exactly that map.

**Acceptance Scenarios**:

1. **Given** D minor over 8 bars and the circle-of-fifths strategy, **When** it runs, **Then** every chord root lies a diatonic fifth below the previous one and the last chord is the tonic.
2. **Given** the deceptive-cadence strategy over 8 bars, **When** its map is read, **Then** the first four-bar phrase ends dominant -> submediant (deceptive) and the last ends dominant -> tonic (authentic).
3. **Given** the secondary-dominant chain with length 3, **When** it runs, **Then** the three chords before the final tonic are dominant sevenths, each resolving down a perfect fifth to the next root.

### User Story 2 - Reharmonize an existing progression (Priority: P1)

A composer already has a chord progression and wants it recoloured: held over a pedal note,
with some chords borrowed from the parallel mode, or with each chord approached by a chromatic
neighbour chord a semitone away.

**Why this priority**: Reharmonization is the other half of the feature (three strategies).

**Independent Test**: The reharmonized map keeps the original chords where the rule says so and changes exactly the chords the rule targets; the rendered notes sound the map.

**Acceptance Scenarios**:

1. **Given** the fixture progression and the pedal-point strategy, **When** it runs, **Then** one bass note on the tonic sounds through the whole span while the upper chords follow the original roots.
2. **Given** the modal-interchange strategy, **When** it runs, **Then** at least one chord is replaced by the parallel-mode chord on the same scale degree and every other chord is unchanged.
3. **Given** the chromatic-approach strategy, **When** it runs, **Then** the second half of each chord span (except the last) holds a chord of the next chord's quality whose root is a semitone above or below the next root.

### User Story 3 - Explicit failures (Priority: P2)

When a reharmonization strategy has no progression to work on, the register cannot hold the
voicing, or the span is too short for the pattern, the user receives a typed failure instead of a
wrong progression.

**Independent Test**: Each impossible input returns the documented error code.

**Acceptance Scenarios**:

1. **Given** no chords in the context, **When** pedal, modal-interchange or chromatic-approach runs, **Then** it fails with `harmony.no_harmony`.
2. **Given** a register of less than an octave, **When** any strategy runs, **Then** it fails with `harmony.infeasible`.
3. **Given** a span shorter than the secondary-dominant chain plus its tonic, or shorter than one four-bar phrase for the deceptive strategy, **When** it runs, **Then** it fails with `harmony.infeasible`.

### Edge Cases

- Minor keys: diatonic chords come from natural minor; cadential dominants are major (raised leading tone).
- Metres 3/4 and 6/8; chords placed per bar (half bars for chromatic approach).
- Context chords that are seventh chords (reharmonization keeps their pitch classes; pedal upper voices use at most three of them).
- Spans that do not fill whole phrases (deceptive cadence): the remainder bars are tonic chords at the start.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every strategy MUST expose a harmonic map: an ordered list of chord spans (start, end, roman label, root pitch class, pitch classes, bass pitch class) covering the span without gaps.
- **FR-002**: Every strategy MUST render its map as chord notes such that, at each span onset, the sounding pitch classes are exactly the span's pitch classes (or a subset of at most three including the root under a pedal) and the lowest sounding pitch class is the span's bass.
- **FR-003**: `hp_circle_of_fifths` MUST use diatonic chords, one per bar, whose roots each fall by a diatonic fifth (7 semitones, or 6 at most once in any seven consecutive moves), ending on the tonic.
- **FR-004**: `hp_descending_thirds` MUST use diatonic chords, one per bar, whose roots each fall by a diatonic third (3 or 4 semitones), ending on the tonic.
- **FR-005**: `hp_ascending_fifths` MUST use diatonic chords, one per bar, whose roots each rise by a diatonic fifth (7 semitones, or 6 at most once in any seven consecutive moves), ending on the tonic.
- **FR-006**: `hp_pedal_point` MUST keep a single bass note on the pedal pitch class (tonic, or the dominant a perfect fifth above it when `pedal` >= 0.5) sounding through the whole span, with upper chords taken from the context chords (same roots), and at least one upper chord not containing the pedal pitch class.
- **FR-007**: `hp_modal_interchange` MUST replace at least one context chord (each with probability `rate`, at least one) with the diatonic chord on the same scale degree of the parallel mode (major <-> natural minor), whose pitch classes are not all in the home scale; all other chords stay identical. Only chords whose root is in the home scale and that have three or four pitch classes are eligible; with no eligible chord the strategy fails with `harmony.infeasible`.
- **FR-008**: `hp_secondary_dominant_chain` MUST end with `length` dominant-seventh chords (major triad plus minor seventh), each root a perfect fifth above the next root, resolving to the tonic triad in the last bar; earlier bars hold the tonic.
- **FR-009**: `hp_deceptive_cadence` MUST build four-bar phrases (tonic, predominant ii or IV, dominant V or V7, cadence chord); every phrase but the last ends with a deceptive cadence (V -> vi, or V -> VI in minor) and the last with an authentic cadence (V -> I); remainder bars are tonic chords at the start.
- **FR-010**: `hp_chromatic_approach` MUST keep each context chord in the first half of its span and fill the second half (except for the last chord) with an approach chord: the next chord transposed a semitone up or down (seeded per change).
- **FR-011**: Strategies MUST fail with `harmony.no_harmony` (reharmonization without context chords) and `harmony.infeasible` (unvoiceable register, span too short); they MUST never return a map that breaks their rule.
- **FR-012**: Context chords, including locked ones, are only read; maps never edit the project's chord track.
- **FR-013**: Seeds vary seventh-chord extensions where the rule allows them, choices such as the predominant and approach direction, and the first voicing; runs are deterministic per seed. Baseline and earlier round-2 fingerprints stay unchanged; catalog grows 156 -> 164; the core stays Qt-free.

### Key Entities

- **Harmony span**: start, end, roman label, root pitch class, pitch classes, bass pitch class, borrowed flag.
- **Harmonic map**: ordered harmony spans covering the requested span.

## Success Criteria *(mandatory)*

- **SC-001**: 8 strategies x 5 seeds x 4 valid contexts satisfy their map rule and render exactly their map (100%).
- **SC-002**: Each map rule fails for each of the other seven strategies on at least one seed in at least one valid context, and for existing chord strategies that use the context progression.
- **SC-003**: Every documented impossible input returns its typed error (100%).
- **SC-004**: Catalog 156 -> 164, zero aliases, 118/118 baseline fingerprints unchanged.

## Assumptions

- Provenance: root-motion and cadence categories from common-practice harmony pedagogy (e.g. Piston, *Harmony*; Aldwell & Schachter, *Harmony and Voice Leading*), modal mixture and applied (secondary) dominants from the same tradition, root-motion classification (Meeùs 2000). All rules, rates and voicing choices are original; no progression from a specific work is copied.
- Voicing reuses the MG-226 voice-leading optimiser (four voices, root position, minimum movement).
- Non-goals: functional analysis of arbitrary input, jazz substitution systems, melody harmonisation, style imitation.
