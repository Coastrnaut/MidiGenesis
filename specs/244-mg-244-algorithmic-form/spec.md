# Feature Specification: MG-244 Algorithmic form

**Feature Branch**: `worktree-agent-a34c28bbf27cd9294` (spec directory `244-mg-244-algorithmic-form`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-244 Algorithmic form: Implement rondo, variation set, arch form, sonata-inspired exposition/development/recapitulation, passacaglia and ground bass development. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six form strategies, theme return and exact duration. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker was found.

- Q: What is the unit of form, and how long is a theme? → A: One bar. Themes, episodes and grounds are seeded one-bar lines; this keeps every form valid for any K >= 5 and makes "exact duration" a per-bar legato cover check.
- Q: How are the seeded lines drawn? → A: Lengths in half beats drawn uniformly from the allowed range (themes and episodes 1-3; secondary theme, grounds 2-4) among values that leave no remainder shorter than the minimum (the whole remainder when nothing else fits); ranks uniform in a four-rank band (theme band, contrast band, or ranks 0..2 for the passacaglia ground). Upper-voice notes of the passacaglia use ranks 4..P - 1.
- Q: What does "theme return" mean for each form? → A: Rondo, variation set, arch, passacaglia (upper voice) and ground bass: the last bar equals the first bar exactly. Sonata: the primary theme returns exactly in bar K - 2 and the secondary theme returns at home (untransposed) in bar K - 1.
- Q: Why at least five bars and eight scale pitches? → A: Five bars are the smallest sonata plan (exposition 2, development 1, recapitulation 2) and give every form at least one contrasting bar; eight ranks hold the theme band plus a disjoint four-rank contrast band (transposition by +4 stays in the register). Smaller inputs fail with `form.infeasible`.
- Q: How are the passacaglia's two voices distinguished, and which role does the ground-bass strategy have? → A: By rank: the ground uses ranks 0..2 and the upper voice ranks >= 4 (rank 3 is never used). `af_ground_bass` is registered for the Bass role, the other five for Lead.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Six forms with exact theme return and exact duration (Priority: P1)

A composer wants whole-piece forms whose section plan is explicit: which bar states the theme, which bar contrasts,
varies or develops it, and where the theme returns. Every voice must fill the requested span exactly, ending on the
last bar line, for any number of bars.

**Why this priority**: The acceptance names six form strategies, theme return and exact duration.

**Independent Test**: The notes are decoded bar by bar into (slot, length, rank) lines and compared with the form plan.

**Acceptance Scenarios** (the form unit is one bar; h = half a beat; N = half beats per bar; ranks = positions among the key's scale pitches in the register; P = number of ranks; b0 = max(0, floor((P - 8) / 2)); theme band = ranks b0..b0 + 3, contrast band = b0 + 4..b0 + 7; K = bars):

1. **Given** `af_rondo`, **When** it runs, **Then** bar i equals the refrain (bar 0) when i is even or i = K - 1; otherwise it equals episode B (bar 1) when floor((i - 1) / 2) is even and episode C (bar 3) when odd; both episodes lie entirely above the refrain (contrast band).
2. **Given** `af_variation_set`, **When** it runs, **Then** bar 0 is the theme, bars 1..K-2 cycle through its exact variations (inversion r -> 2 b0 + 3 - r, retrograde, transposition by +4 ranks, ornamentation: each note of length >= 2 becomes an upper neighbour of one half beat then the note), and bar K - 1 restates the theme.
3. **Given** `af_arch`, **When** it runs, **Then** bar i equals bar K - 1 - i for every i, and every inner bar lies entirely above bar 0 (A B C ... C B A).
4. **Given** `af_sonata`, **When** it runs, **Then** bar 0 states the primary theme, bar 1 the secondary theme transposed +4 ranks, bars 2..K-3 develop the primary theme (its first half, cut at N / 2, played twice and transposed by 4 - ((i - 2) mod 4) ranks), bar K - 2 restates the primary theme and bar K - 1 the secondary theme untransposed.
5. **Given** `af_passacaglia`, **When** it runs, **Then** a ground in ranks 0..2 (notes of 2-4 half beats) repeats unchanged in every bar, and an upper voice in ranks >= 4 has min(N, i + 1) evenly spaced notes in bar i (onset j at slot floor(j N / c)), returning in bar K - 1 to bar 0's upper voice.
6. **Given** `af_ground_bass`, **When** it runs, **Then** bar 0 states a ground (notes of 2-4 half beats) and bar i divides every ground note into min(length, level + 1) parts (leading parts one half beat, ranks alternating r, r + 1, ...), level = min(i, 3), keeping every ground onset; bar K - 1 restates the plain ground.

Every strategy: each voice is legato and covers every bar exactly on the half-beat grid; the last note ends on the span end.

### User Story 2 - Transformations and plans that can be checked by hand (Priority: P1)

1. **Given** a fixed example line, **When** each transformation is applied, **Then** the result equals the hand-computed line; inversion and retrograde are involutions.
2. **Given** a form and a bar count K >= 5, **When** its plan is requested, **Then** it has K labels and the opening section returns at the end (the sonata's primary theme in bar K - 2); for K = 8 the plans are ABACABAA, T123412T, ABCDDCBA, PSDDDDPt, abcdefga (passacaglia densities) and 01233330 (ground levels).

### User Story 3 - Explicit failures, provenance, history (Priority: P1)

1. **Given** fewer than five bars, a register narrower than 12 semitones or holding fewer than eight scale pitches, or more than 8192 half-beat steps, **When** a strategy runs, **Then** it fails with a typed error; an unknown id fails with a typed error.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged and the catalog grows from 249 to 255.

### Edge Cases

- Any K >= 5 is valid (odd K gives an arch with a single centre bar; K = 5 gives a sonata with one development bar).
- The secondary theme, episodes and grounds use lengths that never leave a remainder shorter than their minimum length.
- Context chords (locked or not) are only read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose the duration-preserving transformations (transposition, inversion, retrograde, ornamentation, half-bar fragment, division), the band base and the form plans.
- **FR-002 `af_rondo`** .. **FR-007 `af_ground_bass`**: as in User Story 1, scenarios 1-6.
- **FR-008 (common)**: category `form`, version 1, role Lead (`af_ground_bass`: Bass); diatonic, inside span and register, velocity 1-127, no duplicate note; exact duration; deterministic per seed; work bounded by bars x N.
- **FR-009**: Typed errors `form.infeasible`, `form.budget`, `form.unknown_strategy`.
- **FR-010**: Each strategy's property fails for the other five and for `phrase_rounded`, `motif_repetition`, `motif_sequence_down`, `call_response`, `bass_pedal` and `gc_spanning_tree_form` on at least one seed and context.
- **FR-011**: Themes are seeded and original; no existing work is quoted; 118 baseline fingerprints and earlier fixtures unchanged; catalog 249 -> 255; the core stays free of the UI toolkit; no network.

### Key Entities

- **Line**: one bar of events (slot, length, rank) covering the bar legato.
- **Form plan**: one label per bar.

## Success Criteria *(mandatory)*

- **SC-001**: Transformations and plans equal the hand-computed references (100%).
- **SC-002**: For 6 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) and for K in {5, 6, 7, 13}, the generic rules (including exact duration) and each form property hold (100%) with at least 2 distinct outputs per 5 seeds, and FR-010 holds.
- **SC-003**: Typed failures (100%); catalog 249 -> 255 without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- Forms are simplified, bar-level schemes; "sonata-inspired" means the exposition / development / recapitulation plan with the secondary theme moving from +4 ranks to home, not a full classical sonata.
- Non-goals: harmonic modulation, cadence planning, multi-bar themes, user-editable plans, any network access.
