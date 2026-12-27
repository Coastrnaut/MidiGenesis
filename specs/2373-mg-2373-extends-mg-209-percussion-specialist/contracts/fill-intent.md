# Contract: fill intent and analyze --drums (MG-2373)

- `PercReview analysePercussion(snapshot, PercOptions{.markFillIntents = true})`: `fillIntents` lists every fill of every
  reviewed drum track; `findings`, `playable` and `summary` are the same as unmarked; each finding's `inFill` is true when
  its bar is a fill bar of its track.
- `percussionReviewToJson`: unmarked output is byte-identical to MG-209; marked output adds `fill_intents` and `in_fill`.
- `midigenesis analyze FILE --drums`: the analyze JSON plus `drumReview` = the marked review document of FILE; exit codes
  unchanged. Without `--drums`: unchanged.
- Ranking (unchanged, now asserted): score = round4(0.4 genre + 0.3 fit + 0.3 fill); candidates in descending score,
  ties in attempt order.
