# Feature Specification: MG-262 Tonal tension descriptors

**Feature Branch**: `worktree-agent-a698a932ba2dd3cbd` (spec directory `262-mg-262-tonal-tension-descriptors`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-262 Tonal tension descriptors: Research independently implement pitch-class dispersion, tonal centroid motion, distance to key, tension curve correlation and resolution lag; evaluate legal status before reproducing specific algorithms. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known examples, no perception guarantee, source attribution. Use existing MidiGenesis code and preserve historical gates. Registered in mg.metrics.v1; baseline values byte-identical."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: What is the analysis window? → A: One bar per window following the meter map (bar 0 up to the bar containing the last pitched note end); each pitch class is weighted by the time pitched notes overlap the bar.
- Q: What is the "key" reference point? → A: The centroid of the tonic triad of the key in effect at the bar (minor third for minor-type scales: minor, aeolian, harmonic_minor, melodic_minor, dorian, phrygian, locrian; major third otherwise), equal weights.
- Q: How is the tension proxy formed? → A: proxy = (distance to key / 2 + dispersion) / 2, both terms in 0..1, equal weights; it is documented as a proxy that, for example, rates a bare fifth (C+G) lower than the full tonic triad.
- Q: When has tension "resolved" after a peak? → A: Within a section, at the first later bar whose proxy is at or below the midpoint between the peak and the section minimum; lag = bars from the peak to that bar; if it never happens in the section, lag = bars from the peak to the section end (censored) and the section is counted as unresolved.
- Q: Which sections take part in curve correlation? → A: Sections with at least one non-empty bar; measured value = mean proxy over those bars; planned value = section tension; at least three such sections and non-zero variance on both sides, otherwise unknown.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how tonally spread and how far from the key each bar is (Priority: P1)

A composer wants a per-bar picture of tonal content: how widely the sounding pitch classes are spread
around the circle of fifths (dispersion), how far the bar's tonal centre sits from the key's tonic chord
(distance to key), and how much the centre moves from bar to bar.

**Why this priority**: The baseline has only scale membership and a chord-label tension heuristic; nothing
describes the tonal geometry of what actually sounds.

**Independent Test**: In C major a C major triad bar has distance to key 0; a G or F triad bar 1/3; an
F-sharp major triad bar about 1.288 (far). C+G has dispersion about 0.034 while C+F-sharp has dispersion
1 although both have the same pitch-class entropy.

**Acceptance Scenarios**:

1. **Given** single-chord bars in C major, **When** the per-bar curve is computed, **Then** distances match the worked values (C 0, G 1/3, F 1/3, F-sharp 1.2879) within 1e-4.
2. **Given** the dyads C+G and C+F-sharp, **Then** dispersion differs (0.0341 vs 1.0) while the baseline-adjacent pitch-class entropy is equal.
3. **Given** a progression and its transposition (notes, key and chords moved together), **Then** all values are unchanged.

---

### User Story 2 - Compare the measured tension curve with the planned one (Priority: P1)

A user who planned section tension (0..1 per section) wants to know whether the measured tonal-tension
proxy follows that plan, and how many bars it takes for tension to fall back after a peak.

**Why this priority**: Planned tension is stored per section but only a chord-label heuristic checks it.

**Independent Test**: The known cadence I-V7-I shows the proxy rising on V7 and falling on I. Three
sections planned 0.2/0.5/0.8 whose content goes tonic, dominant seventh, distant chord correlate
positively (> 0.9); reversing the plan correlates negatively. A section C | cluster | cluster | C has a
resolution lag of 2 bars; a section whose peak is its last bar is censored at 1 bar.

**Acceptance Scenarios**:

1. **Given** I-V7-I, **Then** the per-bar proxy at V7 is higher than at both I bars.
2. **Given** the three-section fixture, **Then** curve correlation > 0.9, and < -0.9 with the plan reversed.
3. **Given** the resolution fixture (two four-bar sections), **Then** resolution lag = (2 + 1) / 2 = 1.5 bars, with one unresolved section reported in the explanation.

---

### User Story 3 - Honest limits and provenance (Priority: P2)

A reviewer must see that the values are a tonal-tension proxy, not perceived tension or emotion, with the
sources named and the legal status of reproducing published models recorded.

**Acceptance Scenarios**:

1. **Given** the registry entries, **Then** every formula/direction names it a proxy, and no entry claims perception or quality.
2. **Given** the family documentation, **Then** sources (Lerdahl 2001, Lerdahl and Krumhansl 2007, Herremans and Chew 2016, Farbood 2012) are recorded.

---

### User Story 4 - Unknown instead of zero (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an empty composition or drums only, **Then** all five are unknown.
2. **Given** a single non-empty bar, **Then** centroid motion and resolution lag are unknown while dispersion and distance are known.
3. **Given** fewer than three sections with pitched content, or a flat plan, **Then** curve correlation is unknown.

### Edge Cases

- Bars follow the meter map (bar lengths may change); a bar with no sounding pitched note is skipped (no window), and centroid motion compares consecutive non-empty bars.
- Distance to key uses the key in effect at each bar (key changes honoured).
- Notes contribute the time they overlap a bar; long notes contribute to several bars.
- A section whose tension curve is flat has no peak and is excluded from resolution lag.
- Unknown or custom scale names use a major tonic triad unless the scale is minor-type.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Add five descriptors: `tension.pc_dispersion`, `tension.centroid_motion`, `tension.key_distance`, `tension.curve_correlation`, `tension.resolution_lag`.
- **FR-002**: Provide a per-bar tonal tension curve (bar, dispersion, distance to key, tension proxy, sounding time) as a reusable analysis result.
- **FR-003**: The tension proxy combines distance to key and dispersion with fixed, documented equal weights; it is labelled a proxy everywhere.
- **FR-004**: Each metric is registered in `mg.metrics.v1` with formula, units, direction, advisory target, scope, confidence, unknown conditions, kind and overlap class; values carry raw, units, normalized, confidence, unknown flag and explanation.
- **FR-005**: Non-redundancy against `harmony.scale_alignment`, `longform.tension_resolution`, `longform.energy_arc_fit` and `pitch.class_entropy_weighted` is documented with a disagreeing fixture.
- **FR-006**: Legal/provenance review is recorded before implementation: published models are reimplemented from their mathematical description only, and no third-party code or data is used.
- **FR-007**: Unknown (never zero) per US4.
- **FR-008**: The independent oracle recomputes the family on all reference fixtures with 0 mismatches; the 39 baseline values remain byte-identical.

### Key Entities

- **Tension window**: bar index, sounding time, centroid (point in the circle-of-fifths plane), dispersion, distance to key, tension proxy.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All worked examples match within 1e-4 (geometric values) or 1e-12 (bar counts).
- **SC-002**: The cadence I-V7-I shows a rise then fall in 100% of transpositions to the 12 keys.
- **SC-003**: 100% of US4 unknown cases reported unknown; oracle 0 mismatches over the 7 reference fixtures.
- **SC-004**: Baseline 0 differences; registry 63 -> 68 metrics.

## Assumptions

- Circle-of-fifths geometry is used instead of the spiral array (simpler, no spelling inference, no fitted weights); distances are therefore not numerically comparable with published tension-ribbon values.
- Normalizations: dispersion as is (0..1); distance and centroid motion / 2; correlation (r + 1) / 2; lag / 8 bars (clamped). Targets advisory, uncalibrated until MG-273.
- Non-goals: no perceived-tension or emotion claim, no generation driven by tension, no prolongational analysis, no audio.
