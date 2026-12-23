# Data Model: MG-2374

## OrcRequest (extended)
- `texture`: string; "" (old route) or "voiced_pair"; else `orch.orc.bad_request`.

## Voiced pair (judge)
- Group the part's notes by start tick: every group has exactly 2 notes with |difference| in 3..12; at every group's tick
  at most 2 notes sound (start <= t < end).

## Candidate (unchanged fields)
- `separation`, `centrality`, `score` = round4(0.5 sep + 0.5 cent); order: score desc, ties attempt order.
- `rationale` gains ", voiced pair" only with the style.
