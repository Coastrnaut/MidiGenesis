# Contract: versioned metrics (MG-2063)

Family `versioned`, kind descriptor, appended after `coordination` in this order: voice.parallel_perfect_rate_v2,
harmony.cadence_strength_v2, longform.final_resolution_v2, melody.stepwise_ratio_v2, melody.leap_recovery_v2,
melody.motif_recurrence_v2, melody.contour_variety_v2, melody.range_usage_v2, melody.pitch_entropy_v2,
melody.interval_entropy_v2, melody.phrase_development_v2, harmony.chromaticism_weighted (then MG-2074's
rhythm.accent_alignment_v2).

Each formula text names the old id and the difference ("as <old id>, except ..."). Source: "original implementation;
versioned fix of <old id> (MG-2063, research ruling g019: old id unchanged, CHART reads the old id)".

Relation rows: copies of the old ids' rows (the fixes keep every relation kind); the weighted chromaticism copies the
`harmony.chromaticism` row.

Explanations: v2 melody "<old explanation> [leads: N scored]" or "single lead: <old explanation>"; cadence "K of S
sections end on the tonic of their key"; chromaticism weighted "weighted W (count C distinct non-scale pitch classes)".

Readers: catalogue only (`analyze --all`, `metrics.catalog`, `evaluate.metrics`); not CHART, lock, weight profiles.
