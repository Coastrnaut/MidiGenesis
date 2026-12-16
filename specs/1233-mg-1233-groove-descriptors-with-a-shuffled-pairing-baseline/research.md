# Research: Groove descriptors with a shuffled-pairing baseline

- **What exists**: the five MG-264 descriptors and, for five styles, documented uncalibrated ranges in the style table.
- **Null**: "the parts are not coordinated". Pairing bar i of one part with bar j of another keeps each part's own rhythm.
  In a loop all bars are alike, so this alone returns the value, the failure AC-2 names. A circular shift of the bar's
  onsets by whole sixteenths breaks the phase between parts and keeps the rhythm's shape and number of onsets. Both steps
  are used.
- **Alternatives**: shuffling onsets freely over slots (destroys the part's own rhythm; the null would be too easy to
  beat); shifting a whole part by one amount (too few different draws).
- **Draws**: 200, seed 20261212. Nearest-rank points need no interpolation and are the same on every platform.
- **Scale**: normalized value, so `value` and baseline can be compared; `raw` is shown beside it.
- **Reading**: for `groove.timing_deviation` a value above the baseline means looser timing, not more lock; the output
  keeps each descriptor's registry direction text.
- **Placement**: `--all` only. The legacy `midigenesis analyze --all` text is compared with fixed files and is unchanged.
