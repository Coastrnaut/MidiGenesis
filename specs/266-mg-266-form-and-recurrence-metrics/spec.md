# Feature Specification: MG-266 Form and recurrence metrics

**Feature Branch**: `worktree-agent-a44911bbfdb06deb1` (spec directory `266-mg-266-form-and-recurrence-metrics`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-266 Form and recurrence metrics: Add transposition-normalized self-similarity matrix, repeated block coverage, section contrast, motif recurrence, boundary novelty and phrase-length distribution. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known AABA vs shuffled examples; quadratic work capped. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (offline, Qt-free, no new dependency).

- Q: How is a bar's material made transposition-independent, and how are two bars compared? → A: Bar material = set of (sixteenth slot of the onset in the bar, floor(x + 0.5) without swing; pitch minus the lowest pitch starting in that bar) over pitched notes starting in the bar; similarity = Jaccard |A ∩ B| / |A ∪ B|; 0 when either bar is empty.
- Q: What counts as a repeated block and how is coverage measured? → A: For every lag k >= 1, maximal diagonal runs of identical bars (similarity exactly 1, i.e. equal non-empty material) i..i+R-1 vs i+k..i+k+R-1; the run is a repeated block when min(R, k) >= 2; it covers both occurrences, bars i..i+R-1 and i+k..i+k+R-1. Coverage = covered non-empty bars / non-empty bars.
- Q: What is "motif recurrence" at the form level, and how is section contrast measured? → A: Bar recurrence = share of non-empty bars whose material reaches similarity >= 0.75 with at least one other bar. Form section contrast = mean over consecutive pairs of sections (both with non-empty analysed bars) of 1 - mean similarity over their non-empty bar pairs.
- Q: How is boundary novelty defined? → A: Checkerboard novelty with 2 bars per side at boundary i (between bar i-1 and i), 2 <= i <= B-2: N(i) = mean similarity of the two within-side pairs - mean similarity of the four cross pairs (range -1..1); raw = mean N over declared section starts in that range.
- Q: How are phrases and the phrase-length distribution defined? → A: Melody line (baseline policy: Lead track, else highest pitched track; top note per onset); a phrase ends when the next onset starts at least one beat (ticksPerBeat of its bar) after the latest note end so far; length = (phrase end - phrase start) in quarter notes rounded with floor(x + 0.5); raw = entropy (bits) of the length histogram.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Does the piece repeat in blocks (Priority: P1)

A songwriter wants to see which bars resemble which (a bar-by-bar similarity matrix that ignores
transposition), how much of the piece is covered by repeated multi-bar blocks, and how many bars recur
somewhere else, so that an AABA song can be told apart from the same bars in scrambled order.

**Why this priority**: Form is invisible to every existing metric: the baseline compares one-bar patterns
exactly per track or four-interval figures of the melody, never whole multi-bar blocks across all parts or
transposed returns.

**Independent Test**: An AABA song of 16 bars (A and B four bars each; bars within a section share material,
A and B share none) and the same 16 bars in a fixed shuffled order: mean self-similarity and bar recurrence
are identical for both (they ignore order) while repeated block coverage is 0.75 for AABA and 0 for the
shuffled control.

**Acceptance Scenarios**:

1. **Given** the AABA fixture, **When** form metrics are computed, **Then** the mean bar self-similarity = 0.4, repeated block coverage = 0.75 and bar recurrence = 0.75 exactly.
2. **Given** the shuffled control (same bars, no adjacent pair of bars repeated), **Then** mean self-similarity and recurrence equal the AABA values and repeated block coverage = 0.
3. **Given** the AABA fixture with its second A transposed up a perfect fourth, **Then** all values are unchanged (transposition-normalized).

---

### User Story 2 - Are the sections different and are the boundaries where the changes are (Priority: P1)

A reviewer wants to know how different consecutive sections are in material (not only in density) and
whether the declared section boundaries coincide with points where the material changes (boundary novelty).

**Independent Test**: AABA with sections at bars 0, 4, 8, 12: section contrast = (0.3 + 1 + 1) / 3; novelty
at boundaries 4, 8, 12 = 0, 0.6, 0.6, mean 0.4; the shuffled control with the same declared sections has
lower boundary novelty.

**Acceptance Scenarios**:

1. **Given** the AABA fixture, **Then** form section contrast = 2.3 / 3 and boundary novelty = 0.4.
2. **Given** the shuffled control with the same sections, **Then** boundary novelty is lower than for AABA.

---

### User Story 3 - Phrase lengths (Priority: P2)

A user wants the distribution of melodic phrase lengths (phrases separated by rests of at least a beat)
and a single variety number.

**Acceptance Scenarios**:

1. **Given** four phrases of 4 quarter notes each, **Then** the phrase-length entropy = 0 and the distribution is {4: 4}.
2. **Given** phrases of 4, 4, 8 and 2 quarter notes, **Then** the entropy = 1.5 bits.

---

### User Story 4 - Bounded cost and unknowns (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a piece much longer than the comparison cap, **Then** the similarity work covers at most the first 256 bars and completes in well under a second.
2. **Given** an empty composition, **Then** all six form metrics are unknown; with fewer than two sounding bars the similarity-based ones are unknown; without sections, section contrast and boundary novelty are unknown; with fewer than two phrases, phrase-length entropy is unknown.

### Edge Cases

- Bars without pitched note onsets have no material: they never count as similar to anything and are excluded from the denominators of the similarity-based metrics.
- Drum and percussion tracks are excluded (repeating drum loops would mask the form of the pitched material).
- A run of identical bars (A A A A) counts as a repeated two-bar block.
- Sections that are empty or lie beyond the analysed bars are ignored. Sections are ordered by start bar (ties: declaration order); overlapping sections are allowed and each is evaluated over its own bars (analysis U1).
- Swing and tempo never change any form value; meter changes change bar lengths only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Add six metrics: mean bar self-similarity, repeated block coverage, form section contrast, bar (motif) recurrence, boundary novelty and phrase-length entropy, appended to the versioned registry after the texture family.
- **FR-002**: Each metric is registered with all fields; values carry raw value, units, normalized value, confidence, unknown flag and explanation; all are neutral descriptors.
- **FR-003**: The bar self-similarity matrix, the novelty curve and the phrase lengths are available to callers for inspection.
- **FR-004**: Similarity ignores transposition: a bar and its transposition are identical.
- **FR-005**: Pairwise (quadratic) work is capped at the first 256 bars; the cap is documented and reported in explanations when applied.
- **FR-006**: Unknown (never zero) per US4.
- **FR-007**: Non-redundancy with `longform.repetition_balance`, `melody.motif_recurrence`, `arrangement.section_contrast` and `melody.phrase_development` is documented with fixtures where they disagree.
- **FR-009**: Exact semantics per Clarifications (bar material, Jaccard similarity, diagonal-run blocks, 0.75 recurrence threshold, 2-bar checkerboard novelty at declared section starts, rest-of-one-beat phrase breaks).
- **FR-008**: The independent oracle recomputes all six on the seven reference fixtures with 0 mismatches; the 39 baseline values remain byte-identical.

### Key Entities

- **Bar material**: the set of (sixteenth position in bar, pitch above the lowest onset pitch of the bar) of pitched note onsets in a bar.
- **Similarity matrix**: bar-by-bar Jaccard similarity of bar material.
- **Phrase**: maximal run of melody-line notes separated by rests shorter than one beat.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: AABA, transposed-AABA and shuffled fixtures reproduce the hand-computed values within 1e-12.
- **SC-002**: Repeated block coverage and boundary novelty separate AABA from the shuffled control; mean similarity and recurrence do not (documented order invariance).
- **SC-003**: Pairwise work never exceeds 256 x 256 bar comparisons; a 2,000-bar piece is analysed in under one second.
- **SC-004**: Oracle 0 mismatches over the 7 reference fixtures; baseline 0 differences; registry 86 -> 92 metrics.

## Assumptions

- Normalizations: shares as is; novelty (raw + 1) / 2; entropy / 3 bits (clamped).
- Recurrence threshold 0.75 similarity; novelty kernel 2 bars per side; values uncalibrated (MG-273).
- Non-goals: no automatic form labelling (A/B letters), no audio, no claim that more repetition is better.
- Read-only analysis; locks and approvals unaffected; offline, no new dependency.
