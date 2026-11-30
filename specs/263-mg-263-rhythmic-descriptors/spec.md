# Feature Specification: MG-263 Rhythmic descriptors

**Feature Branch**: `worktree-agent-a698a932ba2dd3cbd` (spec directory `263-mg-263-rhythmic-descriptors`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-263 Rhythmic descriptors: Add onset entropy, inter-onset histogram, duration entropy, syncopation estimate, onset-pattern similarity and metric accent alignment. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known rhythm fixtures across meters and swing. Use existing MidiGenesis code and preserve historical gates. Registered in mg.metrics.v1; baseline values byte-identical; non-redundant vs rhythm.syncopation, rhythm.diversity, rhythm.groove_consistency, rhythm.accent_alignment."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: How is the syncopation estimate defined exactly? → A: Longuet-Higgins & Lee style per track: for consecutive distinct grid onsets N and M of a track, R = the strongest grid position strictly between them; if R is stronger than N, add (level difference); raw = sum / number of consecutive onset pairs over all tracks.
- Q: What is the metrical hierarchy per meter? → A: Sixteenth grid; the bar splits as 4 -> 2x2, 2 -> 2, 3 -> 3, other numerators -> numerator equal pulses; compound 6/8, 9/8, 12/8 split into dotted beats then 3 eighths; each beat then splits in twos down to sixteenths. Level 0 = bar start, deeper levels are weaker.
- Q: How does swing act? → A: Within each quarter note from the bar start, positions before swing x quarter map linearly onto the first half and the rest onto the second half (off-beat eighth at the swing point becomes the straight off-beat) before quantization; swing 0.5 = straight (no change); metadata `analysis.swing`, valid when 0 < s < 1.
- Q: What does accent alignment correlate? → A: Per distinct grid onset (all tracks): summed velocity of notes starting there vs metrical strength (minus the level); Pearson r.
- Q: Which inter-onset intervals? → A: Between consecutive distinct grid onsets of the whole texture, in sixteenths; the registered scalar is the median in quarter notes; the full histogram is available separately.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Meter-aware syncopation and accents (Priority: P1)

A composer wants a syncopation estimate that follows the metrical hierarchy of the declared meter (a note
on a weak position followed by silence or a held note over a stronger position) and a measure of how well
accumulated onset accents line up with metrical strength.

**Why this priority**: The baseline syncopation averages fixed per-note weights for 4/4-like grids and
ignores what follows each note; the baseline accent metric compares only on-beat vs off-beat mean velocity.

**Independent Test**: Straight eighths in 4/4 score 0; off-beat eighths over two bars score 11/7 (the
baseline per-note syncopation reports 0.5 for the off-beat pattern whatever follows each note). The same onsets (every
four sixteenths) score 0 in 3/4 and 1/3 in 6/8. Stacked kick+hat on beats 1 and 3, hat alone on beats 2
and 4, all at equal velocity per note: accent alignment r = 1.5 / sqrt(2.75) = 0.904534, while the
baseline accent alignment is neutral (0.5).

**Acceptance Scenarios**:

1. **Given** the 4/4, 3/4 and 6/8 fixtures, **When** syncopation is computed, **Then** values equal the worked sums (0, 11/7, 1.2, 0 vs 1/3) within 1e-12.
2. **Given** the stacked-accent fixture, **Then** accent alignment raw = 0.904534 (1e-6) and the baseline accent alignment = 0.5.

---

### User Story 2 - Distribution descriptors (Priority: P1)

A reviewer wants to see how spread onsets are across bar positions (onset entropy), the inter-onset
interval histogram and its median, how varied note durations are (duration entropy), and how similar bar
onset patterns are across the whole piece.

**Independent Test**: Quarter notes in one 4/4 bar: onset entropy 2 bits (normalized 0.5). Straight
eighths: inter-onset histogram {2 sixteenths: 7}, median 0.5 quarter notes. Durations of 1, 2, 2 and 4
sixteenths: 1.5 bits. Bars A A B A (A = quarters, B = eighths): pattern similarity 0.875 while the
baseline consecutive-bar groove consistency is 2/3.

**Acceptance Scenarios**:

1. **Given** each fixture, **Then** values equal the worked numbers within 1e-12.
2. **Given** any fixture played at another tempo, **Then** every value is unchanged (tempo invariance).

---

### User Story 3 - Swing (Priority: P2)

A user writing swung music declares a swing ratio; swung off-beat eighths are then read as straight
eighths so every descriptor matches the straight version. Without the declaration, swung eighths are read
literally (e.g. the inter-onset histogram shows 3 + 1 sixteenths).

**Acceptance Scenarios**:

1. **Given** eighths swung 2:1 (off-beat at 2/3 of the beat) and swing declared as 2/3, **Then** all six values equal the straight-eighth values exactly.
2. **Given** the same swung eighths without the declaration, **Then** the histogram is {1: 3, 3: 4} and the median 0.75 quarter notes.
3. **Given** an invalid swing declaration (non-numeric, <= 0 or >= 1), **Then** it is ignored (straight).

---

### User Story 4 - Unknown instead of zero (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an empty composition, **Then** all six are unknown.
2. **Given** a single note, **Then** onset and duration entropy are 0 bits (known) and the other four are unknown.
3. **Given** fewer than three distinct onsets or no accent variance, **Then** accent alignment is unknown.

### Edge Cases

- Drums count (rhythm is texture-wide); notes with zero duration are ignored.
- Onsets are quantized to the nearest sixteenth after optional deswing; an onset rounding into the next bar belongs to that bar.
- Meter changes: each bar uses its own meter and hierarchy; pattern similarity compares only bars of equal length.
- Long rests: a silent downbeat between two onsets counts as a syncopation of the earlier weaker onset.
- Only the first 256 non-empty bars take part in pattern similarity (bounded cost).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Add six descriptors: `rhythm.onset_entropy`, `rhythm.ioi_median`, `rhythm.duration_entropy`, `rhythm.lhl_syncopation`, `rhythm.pattern_similarity`, `rhythm.metric_accent_alignment`.
- **FR-002**: Provide the inter-onset interval histogram (sixteenth-note bins) and the metrical level of any grid position for any supported meter as reusable results.
- **FR-003**: A metrical hierarchy is defined for simple, compound (6/8, 9/8, 12/8) and irregular (5/x, 7/x) meters.
- **FR-004**: Users can declare a swing ratio (setting or composition metadata `analysis.swing`); invalid values are ignored.
- **FR-005**: Each metric is registered in `mg.metrics.v1` with all fields; values carry raw, units, normalized, confidence, unknown flag and explanation.
- **FR-006**: Non-redundancy against `rhythm.syncopation`, `rhythm.diversity`, `rhythm.groove_consistency` and `rhythm.accent_alignment` is documented with disagreeing fixtures.
- **FR-007**: Unknown (never zero) per US4.
- **FR-008**: The independent oracle recomputes the family with 0 mismatches; the 39 baseline values remain byte-identical.

### Key Entities

- **Grid onset**: global sixteenth index, bar, slot in bar, meter, metrical level.
- **Rhythm settings**: swing ratio (default 0.5 = straight).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All worked fixture values match within 1e-12 (1e-6 for the correlation).
- **SC-002**: Declared swing makes swung and straight fixtures identical on all six descriptors.
- **SC-003**: Tempo changes leave all values unchanged; 100% of US4 unknown cases unknown; oracle 0 mismatches over the 7 reference fixtures.
- **SC-004**: Baseline 0 differences; registry 68 -> 74 metrics.

## Assumptions

- Grid resolution is the sixteenth note; finer microtiming is quantized away (it is described by the baseline microtiming metric).
- Normalizations: onset entropy / log2(slots per bar of the longest bar); median IOI / 4 quarter notes; duration entropy / log2(64); syncopation / 4 (clamped); similarity as is; correlation (r + 1) / 2. Targets advisory, uncalibrated until MG-273.
- Non-goals: no groove or pleasure prediction (inverted-U findings are style dependent), no tempo or meter detection, no audio.
