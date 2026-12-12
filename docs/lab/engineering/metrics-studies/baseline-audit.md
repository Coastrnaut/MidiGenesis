# Metric baseline audit (MG-257, schema mg.metrics.v1)

The 39 round-1 metrics (`metricCatalog()` / `computeMetrics()` in `src/analysis/analysis.cpp`) are the
frozen baseline. Their IDs, order, formulas and values are unchanged by round 2. Per-metric formula, units,
direction, advisory target range, scope, confidence rule, unknown conditions, kind and overlap class are
in the generated [metric-catalog.md](../../../../tests/resources/generated/reference/metrics/metric-catalog.md) and [metric-registry.json](../../../metrics/metric-registry.json)
(schema: [metric-schema-v1.json](../../../metrics/metric-schema-v1.json)).

**Metric values are explained estimates of measurable properties, not measures of musical taste or
quality.** Dissonance, irregularity, repetition and silence may be intentional; a conformance score near 1
means "conventional", not "good".

## Frozen regression fixture

- Fixtures (`tests/support/metric_reference_fixtures.h`): `empty`, `single_note`, `drums_only`,
  `c_major_song`, `dissonant_cluster`, `syncopated_expressive`, `reference_trance` (progressive trance,
  128 BPM, D minor, seed 2026 — the preserved round-1 reference song).
- `tests/fixtures/metrics/baseline_v1.txt`: 7 x 39 lines of value, confidence and unknown flag rendered
  with `%.17g` (round-trip exact). Explanations are human text and are not frozen.
- Guards: QtTest `test_metric_registry` and the Qt-free CTest `core.metric_baseline`
  (`metric_tool check`, also run in the `windows-msvc-core` preset). Debug and Release snapshots were
  compared and are byte-identical.
- Changing a baseline metric is not allowed: an improved formula is registered under a new ID; the
  frozen file may only be regenerated together with a schema-version bump in a reviewed change
  (`metric_tool freeze` refuses to overwrite).

## Raw descriptors vs conformance (preference) scores

| Kind | Count | Metrics |
|---|---|---|
| descriptor | 22 | dissonance_rate, harmonic_rhythm_regularity, chromaticism, stepwise_ratio, motif_recurrence, contour_variety, range_usage, pitch_entropy, interval_entropy, syncopation, meter_coherence, rhythm.diversity, density_consistency, groove_consistency, register_collisions, section_contrast, polyphony, repetition_balance, velocity_range, velocity_arc, microtiming, articulation_variety |
| conformance | 17 | scale_alignment, chord_tone_ratio, cadence_strength, voice_leading_smoothness, leap_recovery, phrase_development, accent_alignment, role_separation, density_balance, instrumentation_coverage, energy_arc_fit, theme_recurrence, final_resolution, transition_smoothness, tension_resolution, form_balance, dynamic_arc_fit |

All baseline values are already normalized to 0..1; for baseline entries the raw value equals the
normalized value. New families (MG-258+) report a raw value in physical units (semitones, bits, counts)
plus a documented normalized mapping.

## Redundancy classification

`high-overlap` (expected near-complement / strong correlation; avoid weighting both):
- `rhythm.syncopation` <-> `rhythm.meter_coherence` (both functions of onset metric position).
- `harmony.scale_alignment` <-> `harmony.chromaticism` (same in/out-of-scale partition; time share vs distinct count).
- `longform.final_resolution` <-> `harmony.cadence_strength` (the final chord is the last section's end chord in most songs).

`shared-input` (same intermediate data, different statistic):
- Melody-line interval sequence: stepwise_ratio, leap_recovery, contour_variety, interval_entropy, pitch_entropy, motif_recurrence, phrase_development.
- Section density vector: section_contrast, energy_arc_fit, transition_smoothness; planned energy: energy_arc_fit, dynamic_arc_fit, velocity_arc.
- Bar onset patterns: density_consistency, groove_consistency, repetition_balance.
- Section-end chords: cadence_strength, tension_resolution, final_resolution.
- Cross-track pitch layout: register_collisions, role_separation.

`independent`: dissonance_rate, harmonic_rhythm_regularity, voice_leading_smoothness, range_usage,
rhythm.diversity, density_balance, instrumentation_coverage, polyphony, theme_recurrence, form_balance,
velocity_range, microtiming, articulation_variety.

## Gaps noted for later features

- Melody metrics use a single skyline melody line (Lead, else highest track); no per-track or polyphonic pitch statistics (MG-258).
- Interval entropy and immediate leap recovery exist; magnitude, leap share, gap-fill and repeated-figure length do not (MG-259).
- Chord-tone fit is on-beat and count based only; no duration weighting, non-chord-tone resolution, change rate, common tones, progression entropy or non-tonic cadence types (MG-260).
- `leap_recovery` returns 1.0 (confidence 0.3) when there are no leaps and `dissonance_rate` returns 0 (confidence 0.2) without simultaneities instead of unknown; frozen as-is, new metrics use explicit unknown.

Families added since the audit and their non-redundancy rationale: [round2-families.md](round2-families.md).

Sources consulted for field vocabulary only: research register R04 (MusPy metrics), R05/R06 (jSymbolic); no code copied.
