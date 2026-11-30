# Feature Specification: MG-226 Voice-leading optimization

**Feature Branch**: `worktree-agent-afce6d7f0e324032b` (spec directory `226-mg-226-voice-leading-optimization`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-226 Voice-leading optimization: Implement shortest-path chord voicing, assignment-based voice motion, common-tone retention, contrary outer voices, register-aware voicing and spacing targets. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six strategies with brute-force small oracle and explicit infeasibility. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default, not an owner approval. No genuine blockers.

- Q: What exact penalties and targets do the objectives use? → A: Movement M(a,b) = sum over voices of |a_i - b_i| (voices lowest to highest). Contrary: M + 3 per change with oblique outer motion (exactly one outer voice holds). Register: target T = low + register x (high - low); node penalty 2 x |mean - T|. Spacing: target span S = round((N - 1) x (4 + 3 x spacing)); node penalty 2 x |span - S|. Shortest path and common tone: M only. Hard rules are as in FR-002..FR-007.
- Q: How is the seeded first voicing chosen and how are ties broken? → A: All valid first voicings are ranked by (node penalty, |mean - register centre|, lexicographic pitches); the seed picks uniformly among the best min(12, count). After it, optimisation is deterministic; equal-cost alternatives are resolved by enumeration order (lexicographically smallest voicing).
- Q: How is the output rendered? → A: One voicing per chord event intersecting the span, from max(chord start, span start) to min(chord end, span end); outer voices velocity 84, inner voices 76. For common-tone retention a held pitch extends the previous note instead of starting a new one. Roles: Piano, Chords, Pad, Strings (catalog fixture register 48-84).
- Q: What bounds keep the search small? → A: A register wider than 36 semitones is narrowed to the 36-semitone window centred in it; if a chord still has more than 4,000 valid voicings the run fails with `voicelead.too_large`. Optimisation is exact dynamic programming over chord events (at most 4,000 x 4,000 transitions per change).
- Q: What does the brute-force small oracle cover? → A: An independent exhaustive search over every sequence of valid voicings (3-4 chords, 3-4 voices, register of at most 24 semitones) with the same first voicing as the strategy output; at least 20 cases per objective across keys, progressions and seeds. The assignment oracle compares every permutation matching of old to new voices against every valid next voicing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Smooth chord voicings over a progression (Priority: P1)

A composer has a chord progression and wants a keyboard, pad or string part that voices every
chord with all of its tones and moves smoothly from chord to chord. They choose one of six
voice-leading behaviours: the globally smoothest root-position voicing, free voice motion where each
change is the smallest possible movement, held common tones, outer voices in contrary motion, a
voicing kept in a chosen register, or a voicing that keeps a chosen spread between its voices.

**Why this priority**: Voice-leading is the core deliverable; every behaviour is one catalog strategy.

**Independent Test**: Each strategy, run on several keys, meters and seeds, voices every chord of the
progression with chord tones only, inside the register, and satisfies its own documented rule.

**Acceptance Scenarios**:

1. **Given** the D minor i-VI-III-VII fixture and the shortest-path strategy, **When** it runs, **Then** every chord has its root in the bass and the total voice movement equals the smallest total found by exhaustive search.
2. **Given** the common-tone strategy, **When** two consecutive chords share a pitch class held by a voice, **Then** that voice keeps the same pitch and sounds as one held note across the change.
3. **Given** the contrary-outer strategy, **When** any chord changes, **Then** the lowest and highest voices never move in the same direction.

### User Story 2 - Provably optimal choices on small problems (Priority: P1)

A reviewer wants proof that "optimal" means optimal. For small problems (three or four chords, a
narrow register), an exhaustive search over every possible voicing sequence finds the same best
score that each optimizing strategy reports.

**Why this priority**: Acceptance demands a brute-force small oracle.

**Independent Test**: An exhaustive enumeration written independently of the strategies computes the
best score for each objective; the strategy's output scores exactly that minimum.

**Acceptance Scenarios**:

1. **Given** a three-chord problem with a fixed first voicing, **When** the exhaustive oracle and the strategy run, **Then** their objective values are equal.
2. **Given** a single chord change, **When** the assignment strategy moves the voices, **Then** its movement equals the smallest movement over every valid next voicing.

### User Story 3 - Explicit infeasibility and locks (Priority: P2)

When the register is too narrow for the requested number of voices, the context has no harmony, or
a pinned (locked) voicing cannot satisfy a strategy's rules, the user receives a typed, explanatory
failure instead of a voicing that silently breaks a rule.

**Why this priority**: Constitution IV requires constraints to fail closed.

**Independent Test**: Impossible inputs return the documented error code; locked chords are read,
never modified; pinned voicings are reproduced exactly or the run fails.

**Acceptance Scenarios**:

1. **Given** a one-octave register and four voices, **When** any strategy runs, **Then** it fails with `voicelead.infeasible`.
2. **Given** a context without chords, **When** any strategy runs, **Then** it fails with `voicelead.no_harmony`.
3. **Given** a pinned voicing at one chord, **When** an optimizing objective runs, **Then** that chord receives exactly the pinned voicing, or the run fails with `voicelead.locked` if the pin breaks a hard rule.

### Edge Cases

- Fewer voices than chord tones (three voices, seventh chord): the root is kept and as many distinct chord tones as voices are used.
- More voices than chord tones: tones are doubled at the octave; pitches within one voicing are distinct.
- Meters 3/4 and 6/8 and chords shorter than a bar: one voicing per chord event, clipped to the span.
- Chords that start before the span or end after it are clipped; a single-chord span has no changes and is valid.
- Parameter extremes (voices 3..5, register and spacing bounds) remain feasible in the catalog fixture context.
- Registers wider than 36 semitones are narrowed to the centred 36-semitone window; more than 4,000 voicings for one chord fails with `voicelead.too_large`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST enumerate, for a chord, every valid voicing: N distinct pitches (N = `voices`, 3..5) inside the register, all of them chord tones, containing the root, using min(N, chord size) distinct pitch classes, with every gap between adjacent upper voices at most 12 semitones and the lowest gap at most 19.
- **FR-002**: `vl_shortest_path` MUST keep the chord root in the bass and minimise the total voice movement (sum of semitone distances between corresponding voices, lowest to highest) over the whole span, given its first voicing.
- **FR-003**: `vl_assignment_motion` MUST allow any inversion and, at every chord change, choose the next voicing whose optimal assignment of old to new voices (all matchings enumerated) has the lexicographically smallest (largest single-voice move, total movement) among all valid next voicings (bottleneck-then-total assignment).
- **FR-004**: `vl_common_tone` MUST keep, at every change, each pitch whose pitch class belongs to both chords at the same pitch in the same voice, sound it as one held note across the change, and minimise total movement subject to that rule.
- **FR-005**: `vl_contrary_outer` MUST never move the lowest and highest voices in the same direction at a change, contain at least one strictly contrary change per run when the span has changes, and minimise movement plus a penalty for oblique outer motion.
- **FR-006**: `vl_register_aware` MUST keep every voicing's mean pitch within 4 semitones of a target (`register` parameter, fraction of the register), keep adjacent voices at least 7 semitones apart when the lower one is below MIDI 52 (low-interval limit), and minimise movement plus distance from the target.
- **FR-007**: `vl_spacing_targets` MUST keep every voicing's outer span within 2 semitones of a target span derived from the `spacing` parameter and the voice count, and minimise movement plus deviation from that span.
- **FR-008**: The first voicing MUST be a seeded choice among the best few candidates by the strategy's own preference; everything after it is deterministic for that seed.
- **FR-009**: Strategies MUST fail with `voicelead.infeasible` when a chord has no valid voicing or no sequence satisfies the rules, with `voicelead.no_harmony` when the span holds no chord, and with `voicelead.too_large` when the search bound is exceeded; they MUST never return a rule-breaking result.
- **FR-010**: A reusable optimizer MUST accept pinned voicings per chord (locks) and reproduce them exactly, failing with `voicelead.locked` when a pin breaks a hard rule. Chords (including locked chords) are only read.
- **FR-011**: Baseline (118) and earlier round-2 fingerprints MUST stay unchanged; the composition core stays Qt-free; catalog grows 150 -> 156.

### Key Entities

- **Voicing**: ordered pitches from lowest to highest for one chord event.
- **Objective**: movement plus a strategy-specific node penalty, with hard rules per voicing and per change.
- **Pin**: a locked voicing at one chord index.

## Success Criteria *(mandatory)*

- **SC-001**: 6 strategies x 5 seeds x 4 valid contexts produce valid voicings; at least 3 distinct outputs across 5 seeds per strategy and context.
- **SC-002**: On small problems, each optimizing objective equals the exhaustive-search minimum in 100% of checked cases (at least 20 cases per objective).
- **SC-003**: Signature properties hold for 5/5 seeds per strategy in all four valid contexts; each property fails on at least one seed in at least one valid context for the other five strategies and for the existing `comp_block` and `pad_voice_led` strategies.
- **SC-004**: Narrow register and missing harmony return the documented typed errors in 100% of cases.
- **SC-005**: Catalog 150 -> 156, zero aliases, 118/118 baseline fingerprints unchanged.

## Assumptions

- Provenance: voice-leading parsimony and common-tone practice (e.g. traditional harmony pedagogy; Tymoczko 2011 on voice-leading distance), dynamic programming (Bellman 1957), the assignment problem (Kuhn 1955) and the low-interval-limit idea from orchestration pedagogy. All rules, penalties and thresholds here are original choices; no code or progression is copied.
- Voices are counted lowest to highest; movement between two voicings is the sum of absolute differences of corresponding voices.
- Output is one note per voice per chord event (held tones are merged for common-tone retention), with a fixed velocity profile.
- Non-goals: rhythmic comping patterns, melody harmonisation, figured-bass realisation, learned models, aesthetic claims.
