# Research: MG-2373

## R1 Fill rule
- Decision: reuse `sectionFill` (src/orchestration/specialists/percussion_specialist.cpp): a tom in the last bar, or last
  bar hits >= 1.5 x mean of the other bars (sections of 2+ bars, other bars not empty). Reason `toms` when a tom hit is
  present (checked first, as the rule does), else `density`.
- Alternatives: a new fill detector (rejected: two rules would disagree).

## R2 Keeping the default bytes
- Decision: `PercOptions::markFillIntents` default false; `PercReview::fillIntentsMarked` records it so
  `percussionReviewToJson` writes `fill_intents` and per-finding `in_fill` only when marked. Role reports call the review
  without the option, so they are unchanged.

## R3 Command-line surface
- Decision: `analyze --drums` (a flag in the analyze option table) builds a snapshot from the loaded composition and adds
  `drumReview` (camelCase like the other analyze keys). The default output is unchanged (Music-lane reader).
- Alternatives: a new `drums` command (rejected: the ledger names the diagnosis output).

## R4 Ranking oracle
- Decision: the check recomputes each candidate's score from `genreMatch`, its own `hits` (mean per bar over the section
  bars) and `fill`, with the target from the request (or the current part), and checks descending order with ties in
  attempt order (the candidate id carries the attempt index). Planted rankings: reversed, fill weight 0, density fit 1.
