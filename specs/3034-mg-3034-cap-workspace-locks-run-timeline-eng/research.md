# Research: MG-3034

## R1 Run order
- Decision: `windowRunOrder` of the workflow itself (its stages and batches), so the two can't differ. A copy of the rule did differ: it mixed harmony and lead parts of a batch (MG-1237).
- Rationale: the workflow runs each stage as an even then an odd batch; with several workers the wall-clock order within a batch is not fixed, so the planned order is used (spec edge case).

## R2 Marks
- Decision: rejected = class in {conflict, rejected_answer, truncated, refused, loop_limit}; stopped = every other not-accepted class (not_sent, paused, uncertain, empty_timeout, provider_error).
- Rationale: existing window classes; no new classifier.

## R3 Cascade
- Decision: scan from the end; the chain is the longest suffix of not-accepted windows in run order; it is a cascade when its length >= 2; its first window is the earliest cascading failure; `after` = length - 1.

## R4 Surface
- Decision: `midigenesis_ws compose` JSON key `run_timeline` and one text line, both only when entries exist.
- Alternative: in FullSongReport::toJson; rejected (would change report bytes everywhere).
