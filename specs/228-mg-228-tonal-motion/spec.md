# Feature Specification: MG-228 Tonal motion

**Feature Branch**: `worktree-agent-afce6d7f0e324032b` (spec directory `228-mg-228-tonal-motion`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-228 Tonal motion: Implement pivot modulation, common-tone modulation, direct modulation, sequential modulation, tonicization and return-to-tonic plan. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six strategies, explicit key segments and cadence boundaries. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default, not an owner approval. No genuine blockers.

- Q: Which keys count as closely related for the pivot strategy? → A: Keys whose tonic is a major or minor diatonic triad of the home key: major home V, IV, vi, ii, iii; minor home III, v, iv, VI, VII; the triad's quality gives the new mode. The seed picks among those that offer at least one pivot chord, then among their pivots.
- Q: Which predominant chords are used? → A: ii or IV in a major key, ii° or iv in a minor key (seeded), as diatonic triads of the segment key.
- Q: Which chords can be tonicized? → A: Major home: ii, iii, IV, V, vi; minor home: III, iv, v, VI, VII (seeded). The applied chord is the dominant seventh on the root a perfect fifth above the target root (major triad plus minor seventh).
- Q: What does "diatonic to the segment key" mean for tests? → A: Every pitch class lies in the segment key's natural scale, except chords labelled V or V7 (which may use the raised leading tone in minor) and the applied dominant of a tonicization region.
- Q: Where exactly is a cadence boundary? → A: At the onset of the final tonic bar of each key segment (the plan lists one per key segment, in order). A tonicization region is not a key segment and has no cadence boundary of its own.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Move to a new key in a chosen way (Priority: P1)

A composer wants a chord part that leaves the home key: smoothly through a chord shared by both
keys (pivot), by holding one tone while the harmony slides to a distant key (common tone),
abruptly at a phrase boundary (direct), or by repeating a short cadence pattern on successive
steps (sequence). They receive voiced chords plus an explicit plan: which key is active when, and
where each cadence closes.

**Why this priority**: Four of the six strategies are modulations; the plan makes every key change inspectable.

**Independent Test**: For each strategy the tonal plan lists contiguous key segments covering the span; every segment ends with an authentic cadence in its own key at the listed cadence boundary; the rendered notes sound exactly the planned chords; the modulation-specific rule holds.

**Acceptance Scenarios**:

1. **Given** D minor over 8 bars and the pivot strategy, **When** it runs, **Then** the chord at the key boundary belongs (same pitch classes) to both keys and the new key closes with V(7) -> I.
2. **Given** the common-tone strategy, **When** the key changes, **Then** the last chord of the old key and the first chord of the new key share a pitch class sounded at the same pitch across the change.
3. **Given** the direct strategy, **When** the key changes, **Then** the first chord of the new key shares no pitch class with the last chord of the old key.
4. **Given** the sequential strategy, **When** it runs, **Then** at least two successive two-bar units are exact transpositions of each other by a constant interval, each in its own key segment.

### User Story 2 - Colour a key without leaving it, and come home (Priority: P1)

A composer wants a brief tonicization of a scale degree inside the home key, or a complete
home -> away -> home plan that returns to the tonic.

**Independent Test**: Tonicization has exactly one home key across the span plus one two-bar tonicization region (applied dominant seventh, then its target chord); the return plan has three segments home, away, home with a cadence at the end of each.

**Acceptance Scenarios**:

1. **Given** the tonicization strategy, **When** it runs, **Then** the plan holds one key segment (home) and one region whose first chord is the dominant seventh of the second chord, which is a diatonic non-tonic triad of the home key.
2. **Given** the return-to-tonic strategy, **When** it runs, **Then** the first and last segments are the home key, the middle one is its dominant (major home) or relative major (minor home), and each segment ends with an authentic cadence.

### User Story 3 - Explicit failures (Priority: P2)

**Independent Test**: Too few bars, an unvoiceable register or a key that is neither major nor minor returns a typed error.

**Acceptance Scenarios**:

1. **Given** a 5-bar span, **When** a modulation strategy runs, **Then** it fails with `tonal.infeasible`.
2. **Given** a Dorian key, **When** any strategy runs, **Then** it fails with `tonal.unsupported_key`.

### Edge Cases

- Minor keys: chords from natural minor, dominants major (raised leading tone).
- Metres 3/4 and 6/8: one chord per bar.
- Spans longer than 8 bars: the extra bars extend the home opening (filler chords IV and vi alternating).
- Context chords are ignored for harmony and never modified (these strategies generate their own plan from the key).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every strategy MUST expose a tonal plan: contiguous key segments (start, end, tonic, mode, kind: key or tonicization) covering the span, one chord per bar (start, end, label, root, pitch classes), and cadence boundaries (onset of each segment's final tonic).
- **FR-002**: Every key segment MUST end with an authentic cadence in its key: dominant triad or dominant seventh (major) followed by the tonic triad, in the last two bars of the segment; segment chords are diatonic to the segment key (natural scale; the dominant may raise the leading tone in minor).
- **FR-003**: The home opening of h bars MUST be I, then h - 3 filler chords alternating IV and vi (iv and VI in minor), then V7, I.
- **FR-004**: `tm_pivot_modulation` MUST use h = n - 4 home bars, then pivot, predominant (ii or IV of the new key), V7, I in a closely related key; the pivot is a non-tonic triad with identical pitch classes in the natural scales of both keys; the key boundary is the pivot's onset.
- **FR-005**: `tm_common_tone_modulation` MUST move to a chromatic-mediant key of the same mode (3 or 4 semitones up or down) whose tonic triad shares a pitch class with the home tonic triad and is not diatonic in the home key; the new key starts with its tonic; the shared tone is held at the same pitch in one voice across the change.
- **FR-006**: `tm_direct_modulation` MUST move to a key of the same mode 1 or 2 semitones up or 2 down, starting with its tonic, with no pitch class shared between the last home chord and the first new chord.
- **FR-007**: `tm_sequential_modulation` MUST follow the home opening with two units (V7, I), each a key segment, transposed by d and 2d semitones from home (|d| = `step`, sign seeded).
- **FR-008**: `tm_tonicization` MUST keep one home key segment for the whole span with one tonicization region: bar 2 is the dominant seventh of the chord in bar 3, a diatonic non-tonic major or minor triad of the home key; the rest follows the home opening pattern ending V7, I.
- **FR-009**: `tm_return_to_tonic` MUST plan home (h = n - 5 bars), away (pivot, V7, I in the dominant key, or relative major for minor), home (V7, I).
- **FR-010**: Strategies MUST fail with `tonal.infeasible` (fewer than 8 bars, 6 for tonicization; unvoiceable register) and `tonal.unsupported_key` (mode other than major/ionian or minor/aeolian); they never return a plan that breaks its rule.
- **FR-011**: The rendered notes MUST sound exactly the planned chords (pitch classes and root in the bass), four voices, minimum voice movement; deterministic per seed; seeds vary key choice, pivot, filler and first voicing.
- **FR-012**: Baseline and earlier round-2 fingerprints stay unchanged; catalog grows 164 -> 170; core stays Qt-free; context chords are only read.

### Key Entities

- **Key segment**: start, end, tonic, mode, kind.
- **Cadence boundary**: tick of a segment's final tonic and the segment index.
- **Tonal plan**: segments, chords, cadence boundaries.

## Success Criteria *(mandatory)*

- **SC-001**: 6 strategies x 5 seeds x 4 contexts: plan valid (coverage, cadence per segment, diatonic chords) and notes equal plan (100%).
- **SC-002**: Each strategy-specific rule fails for each other strategy on at least one seed in at least one context.
- **SC-003**: Typed errors for short spans, narrow registers and unsupported keys (100%).
- **SC-004**: Catalog 164 -> 170, zero aliases, 118/118 baseline fingerprints unchanged.

## Assumptions

- Provenance: modulation types (pivot/common-chord, common-tone, direct/phrase, sequential), tonicization and the closely-related-key notion from common-practice pedagogy (e.g. Aldwell & Schachter; Kostka & Payne; Piston); chromatic mediants (e.g. Kopp 2002). Rules, choices and structures are original; no piece is reproduced.
- Rendering reuses the MG-227 renderer and the MG-226 optimiser.
- Non-goals: key-finding analysis of input, enharmonic spelling, long-range form planning (MG-24x form features).
