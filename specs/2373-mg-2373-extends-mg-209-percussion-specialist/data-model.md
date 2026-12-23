# Data model: MG-2373

## PercFillIntent (new)
| field | type | rule |
|---|---|---|
| track | string | drum track name |
| bar | int | 1-based last bar of the section |
| section | string | section label |
| reason | string | `toms` or `density` |
| hits | int | hits in the bar |
| others_mean | double | mean hits of the section's other bars, 2 decimals (0 for a one-bar section) |

## Changes
- PercOptions.markFillIntents (bool, default false).
- PercReview.fillIntents (ordered by bar, then track), PercReview.fillIntentsMarked (bool).
- PercFinding.inFill (bool; written as `in_fill` only when marked).
- Review document when marked: `fill_intents` (array of the fields above) and `in_fill` on every finding.
- analyze output: `drumReview` only with `--drums`.
