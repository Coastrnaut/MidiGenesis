# Data Model: MG-2063

| New id | Old id (unchanged) | What changes |
|--------|--------------------|--------------|
| voice.parallel_perfect_rate_v2 | voice.parallel_perfect_rate | voices paired by part (track), not register rank |
| harmony.cadence_strength_v2 | harmony.cadence_strength | tonic = key in force at the section's last bar |
| longform.final_resolution_v2 | longform.final_resolution | tonic = key in force at the last chord's bar |
| melody.stepwise_ratio_v2 ... melody.phrase_development_v2 (8) | melody.* (8) | every lead scored alone, interval-weighted mean |
| harmony.chromaticism_weighted | harmony.chromaticism (beside it) | duration-weighted count, additive |

Units, ranges, directions and unknown rules equal the old ids' except where the table says; category equal to the old
id's category. Version 2 for `_v2` ids, 1 for the weighted chromaticism.
