# Data model: MG-259

Family `interval`, version 1, category melody, scope = melody line (documented policy).

| id | kind | raw units | normalized | unknown when | overlap |
|---|---|---|---|---|---|
| interval.mean_abs | descriptor | semitones | min(1, raw/12) | < 2 melody notes | shared-input: melody.stepwise_ratio, interval.leap_ratio |
| interval.leap_ratio | descriptor | share of intervals | raw | < 2 melody notes | shared-input: melody.stepwise_ratio, interval.mean_abs |
| interval.contour_reversal_rate | descriptor | reversals per contour step | raw | < 2 non-zero intervals | high-overlap: melody.contour_variety |
| interval.longest_repeat | descriptor | intervals | raw / floor(n/2) | < 3 melody notes | shared-input: melody.motif_recurrence |
| interval.gap_fill | conformance | share of leaps | raw | no leap followed by another interval | shared-input: melody.leap_recovery |
| interval.transition_entropy | descriptor | bits | raw / log2 25 | < 3 melody notes | shared-input: melody.interval_entropy |

Confidence: intervals/64 (moves/64 for reversal; pairs/64 for entropy; leaps/16 for gap fill).
