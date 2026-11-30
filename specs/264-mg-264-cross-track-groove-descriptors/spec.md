# Feature Specification: MG-264 Cross-track groove descriptors

**Feature Branch**: `worktree-agent-a698a932ba2dd3cbd` (spec directory `264-mg-264-cross-track-groove-descriptors`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-264 Cross-track groove descriptors: Add kick-bass alignment, complementary onset coverage, accent agreement, onset collision density and intertrack timing deviation. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Synthetic multitrack tests; genre-conditioned targets. Use existing MidiGenesis code and preserve historical gates. Registered in mg.metrics.v1; baseline values byte-identical."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: How is kick-bass alignment counted? → A: Distinct kick onset ticks K and distinct bass-track onset ticks B; an onset is matched when the other set has an onset within the tolerance; raw = (matched K + matched B) / (|K| + |B|), symmetric.
- Q: What is "complementary coverage" exactly? → A: Over the sixteenth slots of the bars from bar 0 to the last onset bar: (slots occupied by any part - slots of the busiest part) / (all slots - slots of the busiest part), the share of the busiest part's gaps that other parts fill.
- Q: How is the accent profile of a part built? → A: Per part and per (meter, slot in bar) key: mean over onsets of the loudest velocity starting at that slot; for each pair of parts sharing >= 3 keys with variance on both sides, Pearson r; raw = mean r over such pairs.
- Q: How are timing offsets paired? → A: For every pair of parts (earlier track index first), each distinct onset of the first part is paired with the nearest onset of the second part when within the tolerance (ties: the earlier one); raw = mean absolute difference in milliseconds from the tempo map.
- Q: Where do genre targets come from? → A: Documented conventions added to the style-target table (`house`, `funk`, `rock`, `hiphop`), uncalibrated, interpreted with the same mechanism as styles (metadata `analysis.style`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - How the rhythm section locks together (Priority: P1)

A producer wants to know how often kick and bass land together, how well the parts fill each other's
gaps, how often parts hit the same grid position, and how far apart near-simultaneous onsets of different
parts are in milliseconds (laid-back or pushed feel).

**Why this priority**: All existing rhythm metrics treat the texture as one stream; nothing describes the
relation between parts, which is where groove arrangement decisions are made.

**Independent Test**: kick on 4 beats, bass at 0, 720, 960, 1500 ticks: 6 of 8 onsets matched (0.75).
Drums {0,4,8,12}, bass {0,6,10}, lead {2,3,14} sixteenths in one bar: complementary coverage 5/12,
collision density 1/9. Bass 10 ticks behind the drums at 120 BPM: 10.4167 ms.

**Acceptance Scenarios**:

1. **Given** the kick/bass fixture, **When** computed, **Then** kick-bass alignment = 0.75 exactly.
2. **Given** the three-part fixture, **Then** coverage = 5/12 and collision density = 1/9.
3. **Given** the laid-back bass fixture at 120 BPM and at 60 BPM, **Then** timing deviation = 10.4167 ms and 20.8333 ms (physical time, intentionally tempo dependent).

---

### User Story 2 - Do the parts accent the same positions (Priority: P1)

A reviewer wants to know whether parts accent the same bar positions (velocity profiles agree) or play
against each other.

**Independent Test**: drums 120/60/100/60 and bass 110/50/90/50 on the four beats agree perfectly (1.0);
adding a lead with the inverse profile 60/120/60/120 gives the mean of 1, -0.9623 and -0.9623.

**Acceptance Scenarios**:

1. **Given** two parts with proportional accent profiles, **Then** accent agreement = 1.0.
2. **Given** the three-part fixture, **Then** accent agreement = (1 - 2 x 0.9622504) / 3 within 1e-6.

---

### User Story 3 - Genre-conditioned interpretation (Priority: P2)

A user writing house wants tight kick-bass locking and near-zero timing offsets, a funk or hip-hop writer
expects more interlocking and laid-back timing. The same value is interpreted against the declared genre's
advisory range; values themselves never change.

**Acceptance Scenarios**:

1. **Given** a timing deviation of 9 ms (normalized 0.3), **When** interpreted for `house` and `hiphop`, **Then** above and within respectively.
2. **Given** every groove metric, **Then** each of the genres `house`, `funk`, `rock`, `hiphop` has an advisory range, all documented as uncalibrated conventions.

---

### User Story 4 - Unknown instead of zero (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an empty composition, **Then** all five are unknown.
2. **Given** a single part, **Then** coverage, collision density, accent agreement and timing deviation are unknown.
3. **Given** drums without a bass drum note, or no bass track, **Then** kick-bass alignment is unknown.

### Edge Cases

- A part is a track with notes; a whole drum kit track is one part.
- Kick = drum-track notes with GM bass-drum pitches 35 or 36; drum track = role drums/percussion or MIDI channel 10.
- Near-coincidence tolerance is a thirty-second note in ticks (inclusive), so alignment is tempo invariant; timing deviation reports physical milliseconds.
- Grid-based descriptors use the sixteenth grid and declared swing of the rhythm family.
- A part that covers every grid slot leaves nothing to complement: coverage unknown.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Add five descriptors: `groove.kick_bass_alignment`, `groove.complementary_coverage`, `groove.accent_agreement`, `groove.onset_collision_density`, `groove.timing_deviation`.
- **FR-002**: Each metric is registered in `mg.metrics.v1` with all fields; values carry raw, units, normalized, confidence, unknown flag and explanation.
- **FR-003**: Genre-conditioned advisory ranges for the five metrics and four genres are added to the style-target table (interpretation only).
- **FR-004**: Non-redundancy against `arrangement.register_collisions`, `rhythm.groove_consistency`, `rhythm.accent_alignment` and `expression.microtiming` is documented.
- **FR-005**: Unknown (never zero) per US4.
- **FR-006**: The independent oracle recomputes the family with 0 mismatches; the 39 baseline values remain byte-identical.

### Key Entities

- **Part**: track with notes, its onset ticks, grid slots and per-slot velocity.
- **Genre target**: genre name, metric, advisory low/high, rationale.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All synthetic multitrack values match the worked numbers within 1e-12 (1e-6 for correlations, 1e-4 ms for timing).
- **SC-002**: The same value is interpreted differently by at least two genres for every groove metric.
- **SC-003**: 100% of US4 unknown cases unknown; oracle 0 mismatches over the 7 reference fixtures.
- **SC-004**: Baseline 0 differences; registry 74 -> 79 metrics.

## Assumptions

- Normalizations: shares as is; correlation (r + 1) / 2; timing deviation / 30 ms (clamped). Genre ranges are documented conventions, uncalibrated until MG-273, and are not quality judgements.
- Non-goals: no groove or pleasure prediction (Witek et al. 2014 inverted-U is style dependent), no audio analysis, no quantization or humanization changes.
