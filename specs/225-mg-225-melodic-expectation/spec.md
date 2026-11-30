# Feature Specification: MG-225 Melodic expectation

**Feature Branch**: `worktree-agent-ab447a3fe205dd9b9` (spec directory `225-mg-225-melodic-expectation`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-225 Melodic expectation: Implement bounded implication-realization-inspired candidates, leap compensation, phrase arch with focal note, controlled surprise and repetition avoidance using original rules. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five independently reviewed variants, not replication of proprietary engines. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: What exactly is the expectancy formula? → A: For candidate c after p1 (and optional p2): proximity P = max(0, 1 - |c - p1| / 12). Without p2 the score is P. With p2, let i1 = p1 - p2, i2 = c - p1, large = |i1| >= 6. Registral direction RD: if large, 1 when i2 reverses or is 0, else 0; if not large, 1 when i2 continues the direction of i1, 0.5 when i2 = 0, else 0 (when i1 = 0, RD = 0.5). Intervallic difference ID: if large, 1 when |i2| < |i1|; if not large, 1 when ||i2| - |i1|| <= 2. Registral return RR = 1 when |c - p2| <= 2. Score = 0.4 P + 0.25 RD + 0.2 ID + 0.15 RR.
- Q: Who performs the "independent review"? → A: A separate reviewer agent, not the author session, reads the code and tests and reports originality and correctness findings. Its report and the disposition of each finding are stored in `.autonomy/evidence/MG-225/independent-review.md`. This is an agent review, not a human review, and is labelled as such.
- Q: How is a phrase delimited for the per-phrase rules? → A: Every two bars from the start bar; a trailing shorter phrase applies the same rules where it has at least four notes.
- Q: How are notes scored at a phrase boundary? → A: Using the actual previous two notes of the whole line (phrases are not scored in isolation); the first note has no score.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An explainable expectancy score (Priority: P1)

A composer, critic role or the planner asks "how expected is this next note?" and receives a score
from 0 to 1 built from four named, documented components (proximity, registral direction,
intervallic difference, registral return) with original weights. The score is inspired by published
implication-realization ideas, but it is not a reproduction of any published model's coefficients or
of any proprietary engine.

**Why this priority**: Every variant and later critic metric depends on one shared, transparent score.

**Independent Test**: Hand-computed scores for reference three-note contexts match; the score is
bounded in [0, 1], symmetric under transposition, and monotone in proximity for a fixed context.

**Acceptance Scenarios**:

1. **Given** the context 60 -> 62 and candidate 64 (stepwise continuation), **When** scored, **Then** the result equals the documented hand-computed value and exceeds the score of a 9-semitone continuation.
2. **Given** a large leap (6 or more semitones), **When** a reversing step and a continuing leap are scored, **Then** the reversing step scores higher.

### User Story 2 - Five expectancy-driven melody variants (Priority: P1)

The composer chooses one of five behaviours: high-expectancy realisation, leap with compensation,
a phrase arch with one focal high note, controlled surprise (a fixed number of unexpected notes per
phrase, each resolved), and repetition avoidance (no repeated interval pattern, no pitch reused too
soon). Every variant stays in key, register and metre and ends on the tonic approached by step.

**Why this priority**: These are the feature's deliverables (five variants).

**Independent Test**: Each variant satisfies its signature property on five seeds; each property
fails for the other four variants and for existing melody strategies on at least one seed; all
outputs are valid in five contexts.

**Acceptance Scenarios**:

1. **Given** the controlled-surprise variant with one surprise per phrase, **When** expectancy is recomputed for its notes, **Then** each two-bar phrase has exactly one note below the surprise threshold.
2. **Given** the leap-compensation variant, **When** analysed, **Then** every leap of 5+ semitones is followed within three notes by contrary motion covering at least half the leap.

### User Story 3 - Independent review and honest provenance (Priority: P2)

A reviewer who did not write the code checks the five variants for originality (no copied engine,
model coefficients or melodies), for correctness of the stated rules and for test adequacy; findings
and their disposition are recorded with the feature evidence.

**Independent Test**: The review record exists in the evidence folder, lists each variant, and any
issue it raises is either fixed or recorded as a known limitation.

### Edge Cases

- Narrow register (one octave): leaps and surprises may be limited; rules still hold or the variant fails with `expect.infeasible`.
- Register without a tonic: `expect.infeasible`.
- Surprise rate 0: no note below threshold (pure realisation with resolution rules).
- The last two notes form the tonic close and are excluded from surprise and repetition rules.
- Meters 3/4 and 6/8; no harmony (tonic triad).
- Every variant checks its own rule on the finished line; a line that cannot satisfy it (for example too few compensated leaps or surprises) is an `expect.infeasible` failure, never a silent result.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST expose an expectancy score in [0, 1] for a candidate given up to two previous pitches, composed of proximity, registral direction, intervallic difference and registral return with documented original weights.
- **FR-002**: Variant `expect_implication_realization` MUST choose only candidates scoring at least 0.6 (seeded weighted choice among them), never three equal pitches in a row, and reach a measured mean expectancy of at least 0.77 (kRealizationMean; the smoothest existing beam line measures about 0.75).
- **FR-003**: Variant `expect_leap_compensation` MUST include at least two leaps of 5-9 semitones and follow each with contrary steps (2-4 semitones) until at least half the leap is recovered, within three notes.
- **FR-004**: Variant `expect_phrase_arch` MUST give each two-bar phrase a unique highest note placed at a parameterised position (default 65% of the phrase), with lower first and last notes.
- **FR-005**: Variant `expect_controlled_surprise` MUST place exactly k surprise notes (score < 0.35) per phrase (k = `surprises` parameter, 0..2), keep every other note at or above 0.35, and follow each surprise by a note scoring at least 0.6.
- **FR-006**: Variant `expect_repetition_avoidance` MUST never repeat an interval trigram within the `window` parameter (default 32 notes) and never reuse a pitch within the previous three notes (excluding the final two notes).
- **FR-007**: All variants MUST stay diatonic and in register, honour metre, end on the tonic approached by at most two semitones, be deterministic per seed, and fail with typed errors (`expect.infeasible`) instead of breaking rules.
- **FR-008**: The five variants MUST be independently reviewed; the record is stored with the evidence.
- **FR-009**: Baseline and earlier round-2 fixtures MUST stay unchanged; core stays Qt-free.

### Key Entities

- **Expectancy breakdown**: proximity, registral direction, intervallic difference, registral return, total.
- **Variant**: catalog ID, rules, parameters.

## Success Criteria *(mandatory)*

- **SC-001**: Reference scores match hand computation; bounds, transposition invariance and monotonicity hold on 1,000 random contexts.
- **SC-002**: 5 variants x 5 seeds x 5 contexts valid; signature properties hold 25/25 per variant in the fixture context.
- **SC-003**: Signature matrix over 5 new + 3 existing strategies is diagonal (own: 5/5 seeds; others: fail on at least 1 seed).
- **SC-004**: Independent review recorded, no unresolved originality findings.
- **SC-005**: Catalog 145 -> 150, 0 aliases, 118/118 baseline fingerprints unchanged.

## Assumptions

- Provenance: concept of melodic implication and realization (Narmour 1990), its simplified two-factor readings in the literature (e.g. Schellenberg 1997) and gap-fill (Meyer 1956), and expectation/surprise framing (Huron 2006). Weights, thresholds and rules here are original choices; no published coefficients are reproduced.
- Rhythm: one note per beat or two per beat cells from the seeded stream; strong beats prefer chord tones as a soft weight.
- Non-goals: learned models, listening tests, aesthetic claims.
