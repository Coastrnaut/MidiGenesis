# Research: MG-3034

## R1 Run order
- Decision: stage (foundation, rhythm, orchestration from TaskKind, as the time-stop code), then `index % 2` (even batch first), then the window's position in `report.windows` (plan order).
- Rationale: the workflow runs each stage as an even then an odd batch; with several workers the wall-clock order within a batch is not fixed, so the planned order is used (spec edge case).

## R2 Marks
- Decision: rejected = class in {conflict, rejected_answer, truncated, refused, loop_limit}; stopped = every other not-accepted class (not_sent, paused, uncertain, empty_timeout, provider_error).
- Rationale: existing window classes; no new classifier.

## R3 Cascade
- Decision: scan from the end; the chain is the longest suffix of not-accepted windows in run order; it is a cascade when its length >= 2; its first window is the earliest cascading failure; `after` = length - 1.

## R4 Surface
- Decision: `midigenesis_ws compose` JSON key `run_timeline` and one text line, both only when entries exist.
- Alternative: in FullSongReport::toJson; rejected (would change report bytes everywhere).
