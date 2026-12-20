# Contract: equal-cost route tie-break (MG-2121)

## solveMinCost(problem, stream, noise)

- Returns a satisfying line of minimum cost (sum of |interval|, plus seeded per-cell noise in [0, noise) when noise > 0).
- **Tie-break**: when several lines have exactly the same minimum cost, the line returned is the lowest one compared
  cell by cell (the first cell where two lines differ decides; the lower pitch wins). Pitch values are compared; the
  order of a cell's allowed list never matters.
- noise 0 draws nothing from the stream (every seed gives the same line).
- Errors unchanged: `search.invalid`, `search.infeasible`.

## anchoredMelody(input, anchors, maxLeap, stream, noise = 0.5)

- `noise` (clamped 0..4) is passed to both solve passes. Default 0.5 = the MG-1537 output, unchanged.
- noise 0 = the exact route: equal-cost joins are settled by the tie-break above; the same anchors give the same melody
  for every seed.
- Every anchor stays a note at its start, duration, pitch and velocity; errors unchanged (`melody.anchor_invalid`,
  `melody.anchor_out_of_range`, `melody.anchor_overlap`, `melody.anchor_infeasible`).

## Check

CTest `backlog.cap_0504.ac01_documented_tie_break_route` (driver `tie_break_route_check`, pass text
`tie_break_route_check: OK`).
