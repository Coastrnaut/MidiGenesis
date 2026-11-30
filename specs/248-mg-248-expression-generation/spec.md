# Feature Specification: MG-248 Expression generation

**Feature Branch**: `worktree-agent-a5ee0473a15c13ba4` (spec directory `248-mg-248-expression-generation`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-248 Expression generation: Implement phrase crescendo, cadence ritardando, articulation contrast, accent shaping, rubato compensation and coordinated ensemble timing. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six strategies preserving note lifecycle and global duration. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker was found.

- Q: How is the base line drawn so tests can reproduce it? → A: From the strategy's own stream before any other draw: a first rank uniform over the register's scale pitches, then per note a duration of 1 or 2 half beats (uniform, truncated at the bar end) and, after the first note, a rank step uniform in {-2, ..., +2} reflected at the register edges. The function is exposed so tests reproduce the base from the same substream.
- Q: How are melodic peaks for accent shaping defined at the line ends? → A: A peak is strictly higher than both the previous and the next note of the whole line; the first and last notes are never peaks.
- Q: How are durations set after a timing map moves onsets? → A: Legato: each note ends at the next (moved) onset of its voice, the last note of the line at the span end; a note never crosses a bar line because every bar line keeps its onset.
- Q: How are the ensemble deviations and the second voice drawn? → A: After the base line: one deviation sign per non-bar-line beat in time order (uniform in {-d, +d}); the second voice needs no draws. The melody's notes starting on such a beat move with the accompaniment; a note starting off the beat keeps its onset.
- Q: Why is the comparison done against a base reproduced from the stream rather than inferred from the notes? → A: It makes "lifecycle preserved" exact (same pitches, same count, same order); for comparators the base is reproduced from the comparator's own substream, so the six strategies are separated by their rules, not by different random streams.

## User Scenarios & Testing *(mandatory)*

Common terms: every strategy first draws a **base line** from its stream: a monophonic, legato line on the half-beat
grid (h = half a beat) whose notes last 1 or 2 half beats, never cross a bar line, start at the span start and end at
the span end, with seeded scale pitches in the register and velocity 80. Expression then changes only velocity,
timing, duration and articulation by exact rules. **Note lifecycle preserved** means the output has exactly the base
line's notes in the same order with the same pitches, every note with positive duration, onsets strictly increasing
and no overlap. **Global duration preserved** means the first onset is the span start, every bar line keeps an onset,
and the last note's inter-onset slot ends at the span end.

### User Story 1 - Dynamics (Priority: P1)

A composer wants dynamics shaped by phrase and metre, stated as exact formulas rather than "feel".

**Independent Test**: Recompute every velocity from the base line and the formula.

**Acceptance Scenarios**:

1. **Given** `ex_phrase_crescendo`, **Then** onsets and durations equal the base line; with phrases of two bars (the last may be one bar) starting at ps and ending at pe, each note's velocity is 56 + round(48 (t - ps) / (pe - ps)) for its onset t, so velocities never fall inside a phrase and restart at 56 on each phrase.
2. **Given** `ex_accent_shaping`, **Then** onsets and durations equal the base line and velocity = 60 + 12 w + (12 if the note is higher than both neighbours, else 0), with metric weight w = 3 on a bar line, 2 on another strong beat (beat 3 of four-beat bars, beat 4 of six-beat bars), 1 on another beat and 0 off the beat.

### User Story 2 - Timing (Priority: P1)

A composer wants slowing at cadences and give-and-take rubato without drifting from the bar lines.

**Acceptance Scenarios**:

1. **Given** `ex_cadence_ritardando`, **Then** in cadence bars (every fourth bar, b mod 4 = 3, and the last bar) each base onset at offset u in a bar of length L moves to round(L w(u / L)) with w(x) = x / 2 + x^2 / 2 (inter-onset gaps grow through the bar); other bars keep base onsets; notes stay legato, velocities stay 80.
2. **Given** `ex_rubato_compensation`, **Then** each bar has a seeded r in {0.1, 0.2, 0.3} and each onset moves to round(L w_r(u / L)) with w_r(x) = (1 + r) x for x <= 1/2 and (1 + r) / 2 + (1 - r) (x - 1/2) otherwise: the first half is stretched, the second compressed by the same time, so every bar line is kept; notes stay legato, velocities stay 80.
3. **Given** `ex_ensemble_timing`, **Then** a second voice (velocity 64) plays one note per beat, one octave below the line's note sounding at that beat when that pitch is in the register, otherwise the lowest scale pitch of the register; for every beat that is not a bar line a seeded deviation of exactly +d or -d (d = beat / 16) moves the onsets of both voices at that beat together; bar lines and off-beat onsets are not moved; each voice stays legato.

### User Story 3 - Articulation (Priority: P1)

1. **Given** `ex_articulation_contrast`, **Then** onsets equal the base line; bars alternate legato and staccato so that the last bar is legato (bar b is legato when bars - 1 - b is even): legato notes last their whole inter-onset slot and are marked legato, staccato notes last half of it (integer division) and are marked staccato; velocities stay 80.

### User Story 4 - Explicit failures, provenance, history (Priority: P1)

1. **Given** a register narrower than 12 semitones, fewer than 2 beats per bar or more than 8192 half-beat steps, **Then** the strategy fails with `expr.infeasible` or `expr.budget`; an unknown id fails with `expr.unknown_strategy`.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged and six ids are appended (279 -> 285 on this branch).

### Edge Cases

- A one-bar span is a single phrase and a cadence bar.
- Rounded timing maps keep onsets strictly increasing because every map has slope at least 1/2 and the grid step is at least 60 ticks.
- Context chords are only read (ensemble timing uses no harmony); locked chords are never modified.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose the base line, the two timing maps, the metric weight and the six strategies' entry point, so the rules can be recomputed independently.
- **FR-002 `ex_phrase_crescendo`** .. **FR-007 `ex_ensemble_timing`**: as in User Stories 1-3.
- **FR-008 (common)**: category `expression`, role Lead, version 1, no parameters; note lifecycle and global duration preserved (ensemble: per voice); diatonic, in register, velocity 1..127; deterministic per seed; bounded work.
- **FR-009**: Typed errors `expr.infeasible`, `expr.budget`, `expr.unknown_strategy`.
- **FR-010**: Each strategy's property (base equality plus its rule) fails for the other five and for `gv_accent_redistribution`, `gv_push_pull`, `gv_swing_curve`, `ne_delayed_climax`, `contour_arch` and `riser_build` on at least one seed and context.
- **FR-011**: 118 baseline fingerprints and earlier fixtures unchanged; ids appended; core free of the UI toolkit; no network; no imitation of named performers or recordings.

### Key Entities

- **Base line**: the seeded, legato half-beat line the expression is applied to.
- **Timing map**: w(x) on [0, 1] with w(0) = 0, w(1) = 1 applied per bar.

## Success Criteria *(mandatory)*

- **SC-001**: For 6 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) lifecycle, global duration and each rule hold (100%) against the base line reproduced from the same stream, with at least 2 distinct outputs per 5 seeds.
- **SC-002**: FR-010 holds for every strategy against every comparator.
- **SC-003**: Typed failures 100%; catalog grows by six without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- The rules are deterministic performance-rule style shaping (cf. existing register sources S026 KTH rule system, S027 phrase dynamics); constants are original and no perceptual or "human-like" claim is made.
- Non-goals: tempo-map changes (timing is expressed in note positions), MIDI controller curves, learned performance models, multi-track output.
