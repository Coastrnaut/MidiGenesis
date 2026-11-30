# Feature Specification: MG-261 Voice-leading descriptors

**Feature Branch**: `worktree-agent-a698a932ba2dd3cbd` (spec directory `261-mg-261-voice-leading-descriptors`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-261 Voice-leading descriptors: Add assignment cost, outer-voice contrary motion, voice crossing, spacing, unresolved tendency tones and parallel interval rate. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Brute-force voicing oracle and style-aware interpretation. Use existing MidiGenesis code and preserve historical gates. Registered in mg.metrics.v1 (raw + units, normalized, confidence, explicit unknown, scope), non-redundant vs the 39 baseline + 18 round-2 metrics; baseline values byte-identical."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: Which notes form the sonorities for assignment cost, outer voices, spacing and parallels: chordal tracks only or the whole pitched texture? → A: The whole pitched texture (every non-drum track), sampled at every distinct pitched onset (notes sounding at that tick, sustained notes included); this deliberately differs from the baseline, which reads chordal tracks only.
- Q: What are "voices" for crossing when parts are separate tracks? → A: Each pitched track is one part; parts are ordered by median pitch; at each shared onset the lower part crosses when its highest sounding pitch is above the lowest sounding pitch of the higher part.
- Q: How are pitch-class sets of different sizes assigned? → A: Every pitch class of the smaller set moves to a distinct pitch class of the larger set (minimum total circular distance); each remaining pitch class of the larger set adds its distance to the nearest pitch class of the smaller set.
- Q: Where does the style used for interpretation come from? → A: An explicit style argument, or composition metadata `analysis.style`; absent or unregistered styles use the registry's genre-neutral advisory range.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Measure how chords move (Priority: P1)

A composer wants to know how far the pitch content moves between successive sonorities independent of
voicing and register (minimal voice-leading assignment), how often the outer voices move in contrary
motion and how often voice pairs move in parallel perfect intervals.

**Why this priority**: The only baseline voice-leading metric pairs sorted register pitches inside chordal
tracks, so a mere inversion of the same chord looks like large motion and no parallel or outer-voice
behaviour is described.

**Independent Test**: C major root position (C4 E4 G4) followed by its first inversion (E4 G4 C5): the
baseline smoothness reports average movement of 4 semitones while the assignment cost is 0. C E G -> C F A
costs 3 semitones. Outer voices C3/E5 -> D3/D5 move contrary; a pair of voices moving C4/G4 -> D4/A4 is a
parallel fifth.

**Acceptance Scenarios**:

1. **Given** the inversion fixture, **When** descriptors are computed, **Then** assignment cost = 0 while the baseline smoothness is 1 - 4/12.
2. **Given** random small pitch-class sets, **When** the minimal assignment cost is computed, **Then** it equals an exhaustive (brute-force) search over every assignment, in the native tests and in the independent oracle.
3. **Given** hand-built progressions, **Then** outer-voice contrary motion and parallel perfect-interval rate equal the hand counts.

---

### User Story 2 - Describe voice order, spacing and tendency tones (Priority: P1)

A reviewer wants to see when a lower part crosses above a higher part, when upper voices are spaced wider
than an octave, and how often leading tones and dominant sevenths are left unresolved.

**Why this priority**: These are the classic part-writing observations; none is measured today.

**Independent Test**: a lead line dipping below the piano's top note on 1 of 4 shared onsets gives
crossing 0.25; a sonority C3 C4 E5 G5 has an upper gap of 16 semitones (wide); a leading tone B4 moving
to C5 is resolved, B4 -> A4 is not.

**Acceptance Scenarios**:

1. **Given** the crossing fixture, **Then** crossing rate = 1/4.
2. **Given** two of four sonorities with an upper-voice gap above an octave, **Then** spacing wide rate = 0.5; a wide bass-to-tenor gap alone does not count.
3. **Given** three leading tones (two resolve up by semitone) and one dominant seventh resolving down by step, **Then** unresolved tendency rate = 1/4.

---

### User Story 3 - Interpret values per style (Priority: P2)

A user writing a chorale and a user writing electronic pop want different advisory ranges: parallel
fifths and unresolved leading tones are conventional faults in common-practice part writing but normal in
power-chord rock or synth pop. Values stay neutral descriptors; only the advisory interpretation differs.

**Independent Test**: the same parallel-interval value is reported "above" the common-practice range and
"within" the pop/rock range; a style without an entry falls back to the genre-neutral registry range;
unknown values interpret as unknown.

**Acceptance Scenarios**:

1. **Given** a parallel perfect rate of 0.5, **When** interpreted for `common_practice`, **Then** the result is above range; for `pop_rock` within range.
2. **Given** an unregistered style name, **Then** the registry's advisory range is used.
3. **Given** an unknown value, **Then** interpretation is unknown, never below/within/above.

---

### User Story 4 - Unknown instead of zero (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an empty composition, drums only, or a single monophonic line, **Then** every descriptor that needs simultaneous notes is unknown.
2. **Given** a melody with no leading tone and no dominant seventh, **Then** unresolved tendency rate is unknown.
3. **Given** a single pitched track, **Then** crossing rate is unknown (no pair of parts).

### Edge Cases

- Sonorities whose pitch content is identical to the previous one are not transitions.
- Doubled pitch classes collapse for the assignment cost; unequal chord sizes are allowed (extra pitch classes move to their nearest counterpart).
- Parallel intervals are evaluated only between sonorities with the same number of distinct pitches (positional voices); compound intervals (fifth -> twelfth) count by interval class.
- Tracks with equal median pitch have no defined order and are not compared for crossing.
- The final note of a line cannot resolve and is excluded.
- Values are never a quality judgement: parallel fifths, crossings and unresolved tones may be intentional.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Add six descriptors: `voice.assignment_cost`, `voice.outer_contrary_motion`, `voice.crossing_rate`, `voice.spacing_wide_rate`, `voice.unresolved_tendency`, `voice.parallel_perfect_rate`.
- **FR-002**: The assignment cost is octave and permutation invariant (minimal total circular pitch-class displacement) and transposition invariant; it is exposed as a reusable function so it can be checked against brute force.
- **FR-003**: Each metric is registered in `mg.metrics.v1` with formula, units, direction, advisory target range, scope, confidence rule, unknown conditions, kind and overlap class, and reports raw value with units, normalized value, confidence, unknown flag and explanation.
- **FR-004**: Non-redundancy against `harmony.voice_leading_smoothness`, `arrangement.register_collisions` and the interval family is documented with a fixture where the values disagree.
- **FR-005**: Style-aware interpretation: a documented table of advisory ranges per style (`common_practice`, `pop_rock`, `electronic`) and per metric; interpretation of a value against a style returns below / within / above / unknown, falling back to the registry range when the style has no entry. Styles never change raw or normalized values. The style comes from an explicit argument or composition metadata `analysis.style`.
- **FR-006**: Unknown is reported (never zero) when the required simultaneities, parts, transitions or tendency tones are absent.
- **FR-007**: The independent oracle recomputes the family from dumped notes with an exhaustive assignment search, 0 mismatches over all reference fixtures.
- **FR-008**: The 39 baseline values remain byte-identical; the round-1 catalog and composite are unchanged.

### Key Entities

- **Sonority**: sorted distinct pitches sounding at a pitched onset (all pitched tracks).
- **Style target**: style name, metric id, advisory low/high on the normalized value, rationale.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All hand-computed fixture values match within 1e-12.
- **SC-002**: The minimal assignment equals exhaustive search on at least 200 generated pitch-class-set pairs (sizes 1-5).
- **SC-003**: 100% of the unknown cases in US4 are reported unknown; oracle 0 mismatches over the 7 reference fixtures.
- **SC-004**: Baseline regression shows 0 differences; registry grows from 57 to 63 metrics.
- **SC-005**: All six values are unchanged when a fixture is transposed (notes, key and chords moved together).

## Assumptions

- Key for tendency tones is the composition key; leading tone = pitch class one semitone below the tonic (raised seventh in minor); dominant seventh = chord containing root, major third, fifth and minor seventh above its root.
- Normalizations: assignment cost / 12 semitones (clamped); shares as is. Target ranges are advisory and uncalibrated until MG-273.
- Non-goals: no automatic re-voicing, no generator changes, no claim about perceived quality, no counterpoint rule engine.
