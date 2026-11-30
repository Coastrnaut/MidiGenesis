# Feature Specification: MG-247 Instrument idioms

**Feature Branch**: `worktree-agent-a5ee0473a15c13ba4` (spec directory `247-mg-247-instrument-idioms`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-247 Instrument idioms: Implement piano hand allocation, string section divisi, guitar-friendly voicing, wind breath rests and brass call-response. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five strategies with practical constraints and exceptions. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default chosen by the implementing agent, not an owner approval. No genuine blocker was found.

- Q: How is the piano voicing built each beat? → A: Bass = lowest root-pitch-class pitch in [E.low, E.low + 11] that has a chord tone above it inside E (else, the exception: the lowest chord tone in E); a second left-hand note is added with probability 1/2, chosen uniformly among chord tones in (bass, bass + 12] that leave a chord tone above them inside E; the right hand takes up to three consecutive chord tones starting at a seeded chord tone above the left hand, stopping at E.high or 12 semitones above its first note.
- Q: How are divisi windows defined so lower parts always fit? → A: k_b is drawn uniformly from {1, 2, 3} per bar; the top part walks by -1, 0 or +1 rank over scale pitches in [E.low + 12, E.high]; part j below (j = 2, 3) is taken from [max(E.low + 6 (k_b - j), above - 12), above - 3], highest chord tone first, else highest scale pitch.
- Q: How is a guitar voicing chosen? → A: For window starts f0 = 1..9 (frets f0..f0 + 3) each string offers "skip", its open string and its window frets whose pitch is a chord tone inside E; every combination with >= 3 notes and pitches strictly ascending in string order is a candidate (duplicates removed, ordered by pitch list); one candidate is drawn uniformly per beat.
- Q: How are breath phrases and call rhythms drawn? → A: Wind phrase length L is drawn from {8, 10, 12, 14, 16} half beats; if the remaining span is <= L half beats the phrase runs to the span end, else it lasts L and is followed by one half-beat rest. Inside a phrase notes last 1 or 2 half beats (seeded, truncated at the phrase end) and pitches step by at most 7 semitones (seeded among scale pitches within 7 semitones). A brass call bar fills bar - h with notes of 1 or 2 half beats (seeded, truncated), pitches from upper-half chord tones (else upper-half scale pitches); the response repeats that rhythm with lower-half chord tones (else lower-half scale pitches).
- Q: What happens at the 12-semitone narrow register for each idiom? → A: All five remain feasible in the five standard contexts; the only failure paths are the typed errors of User Story 4 (checked by tests with dedicated inputs).

## User Scenarios & Testing *(mandatory)*

Common terms: h = half a beat; ranks number the scale pitches of a register from the lowest; the **effective
register** E is the requested register intersected with the strategy's documented instrument range (general
practice values: piano 21-108, violin section 55-103, guitar in standard tuning E2 A2 D3 G3 B3 E4 = 40 45 50 55 59 64
with frets 0-12, so 40-76; winds and brass use the requested register). Chord tones are those of the context chord
at the onset (the key's tonic triad without harmony). Each idiom is a **practical constraint** checkable from the
notes; each **exception** is a stated, deterministic fallback, never a silent violation.

### User Story 1 - Keyboard and string idioms (Priority: P1)

An arranger wants keyboard and string parts that real players can play: two hands that each stay within an octave
and never cross, and a violin section that divides into two or three parts only where the harmony asks for it.

**Independent Test**: Read hands, parts and spacing from the notes and check every constraint exactly.

**Acceptance Scenarios**:

1. **Given** `ii_piano_hands`, **Then** every beat carries one block lasting one beat; the left hand (velocity 70) has 1 or 2 notes and the right hand (velocity 88) 1 to 3 notes; each hand spans at most 12 semitones; the highest left-hand note is below the lowest right-hand note; every note is a chord tone inside E. Exception: when no chord tone lies above a root-position bass inside E, the bass is the lowest chord tone in E (an inversion).
2. **Given** `ii_string_divisi`, **Then** every beat carries one homorhythmic block lasting one beat at velocity 84; the number of parts k_b in {1, 2, 3} is constant within each bar (divisi changes only at bar lines); adjacent parts are 3 to 12 semitones apart; the top part moves by at most one rank between beats and stays at or above E's low + 12; every note lies in E. Exception: a lower part is a chord tone when one fits its window, otherwise the highest scale pitch of the window.

### User Story 2 - Guitar voicings (Priority: P1)

An arranger wants guitar chords that fit the hand: one note per string, fretted notes inside a four-fret window,
open strings allowed.

**Acceptance Scenarios**:

1. **Given** `ii_guitar_voicing`, **Then** every beat carries one strummed chord lasting one beat at velocity 80 with at least 3 notes, all chord tones inside E, and the notes can be assigned to distinct strings in string order with ascending pitch, frets 0 to 12, and all non-zero frets within a span of 3 frets. Exception: open strings are allowed outside the window. A chord with no such voicing fails with a typed error.

### User Story 3 - Wind and brass breathing (Priority: P1)

An arranger wants wind and brass lines that leave time to breathe.

**Acceptance Scenarios**:

1. **Given** `ii_wind_breath`, **Then** the line is monophonic on the half-beat grid; it consists of legato phrases of at most 16 half beats (8 beats) separated by breath rests of exactly h; the first phrase starts at the span start and the last phrase ends at the span end or one half beat before it; every interval inside a phrase is at most 7 semitones; notes have velocity 84 except the last note of every phrase followed by a breath, which has 72.
2. **Given** `ii_brass_call_response`, **Then** bars alternate call (even bars, velocity 100, ranks in the upper half floor(P / 2)..P-1) and response (odd bars, velocity 80, ranks in the lower half); each bar is a legato line from the bar start that ends exactly h before the bar end (a breath); every response bar has exactly the onsets and durations (relative to its bar) of the preceding call bar, and every response pitch is below every pitch of that call.

### User Story 4 - Explicit failures, provenance, history (Priority: P1)

1. **Given** an effective register narrower than 12 semitones, a meter with fewer than 2 beats per bar, no scale pitch in [E.low + 12, E.high] for `ii_string_divisi`, or a chord without a guitar voicing, **Then** the strategy fails with `idiom.infeasible`; more than 8192 half-beat steps fail with `idiom.budget`; an unknown id fails with `idiom.unknown_strategy`.
2. **Given** the catalog after the feature, **Then** the 118 baseline fingerprints and earlier fixtures are unchanged and five ids are appended (274 -> 279 on this branch).

### Edge Cases

- A 12-semitone register keeps every idiom feasible for the five standard contexts (the divisi top part may then be a single pitch; variety comes from the divisi counts).
- Without harmony the tonic triad is used; context chords (locked or not) are only read.
- A register partly outside an instrument range is intersected with it; the result must still span 12 semitones.
- Chord tones are taken among the scale pitches of E; a chord with fewer than two such tones in E fails `ii_piano_hands` with `idiom.infeasible`.
- `ii_brass_call_response` copies rhythms between bars, so it requires equal bar lengths across the span (otherwise `idiom.infeasible`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expose the instrument ranges, the guitar tuning, the guitar fingering check and the strategies' entry point.
- **FR-002 `ii_piano_hands`** .. **FR-006 `ii_brass_call_response`**: as in User Stories 1-3.
- **FR-007 (common)**: category `idiom`, version 1, no parameters, roles Piano, Strings, Guitar, Winds and Brass respectively; notes inside the span and E, diatonic, velocity 1..127; deterministic per seed; bounded work (at most 8192 half-beat steps; at most 9 windows x 3^6 guitar candidates per chord).
- **FR-008**: Typed errors `idiom.infeasible`, `idiom.budget`, `idiom.unknown_strategy`.
- **FR-009**: Each strategy's property fails for the other four and for `comp_block`, `vl_spacing_targets`, `at_stride`, `call_response`, `contour_arch` and `ot_antiphonal` on at least one seed and context.
- **FR-010**: 118 baseline fingerprints and earlier fixtures unchanged; ids appended; core free of the UI toolkit; no network; no imitation of named works or performers; instrument values are general practice, not a claim about any specific instrument model.

### Key Entities

- **Effective register**: requested register intersected with the instrument range.
- **Hand / part / voicing / phrase**: roles read from velocity, onset groups and rests.

## Success Criteria *(mandatory)*

- **SC-001**: For 5 strategies x 5 seeds x 5 contexts (4/4, 3/4, 6/8, a 12-semitone register, 4/4 without harmony) the generic rules and each idiom property hold (100%) with at least 2 distinct outputs per 5 seeds.
- **SC-002**: FR-009 holds for every strategy against every comparator.
- **SC-003**: Typed failures 100%; catalog grows by five without aliases; 118/118 baseline fingerprints unchanged.

## Assumptions

- Ranges, tuning, hand span (one octave), the four-fret window and breath lengths are simplified general-practice defaults; real players and instruments vary, and no playability guarantee beyond the stated constraints is claimed.
- Non-goals: pedalling, bowing and articulation marks, transposing instruments (all pitches are sounding pitches), alternate tunings, capo, multi-track output, perceptual claims.
