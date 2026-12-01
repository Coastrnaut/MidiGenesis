# Data model: MG-373 Parallel role execution

No migration. Stored: MG-363 candidate records and their draft branches (one per accepted generation result, merged
or conflict), one merged draft version (`ws::saveCandidate`, branch stem `parallel/<first key>`, agent role `lead`).
Nothing on main.

## Job outcomes (plan order)

| Situation | Outcome | Stored |
|---|---|---|
| analysis job, result accepted or summarized | analysis (findings counted) | nothing |
| generation, accepted, disjoint from earlier merged | merged | candidate + part of merged draft |
| generation, accepted, overlaps an earlier merged result | conflict (cells, earlier key) | candidate only |
| result quarantined by ingestion | quarantined (first issue code) | nothing |
| work returned `budget.shared_exhausted` or orch.parallel.budget_* | budget_exhausted | nothing |
| work returned orch.parallel.cancelled / budget cancelled | cancelled | nothing |
| any other error or exception | failed (code; exception -> orch.parallel.exception) | nothing |

Overlap: `overlapCells(a, b)` non-empty, or either footprint `whole`.

## Shared budget

| Field | Rule |
|---|---|
| calls | +1 per successful reservation; refused when calls == maxCalls (maxCalls > 0) |
| tokens + reservedTokens | refused when tokens + reservedTokens + worst case > maxTokens (maxTokens > 0) |
| time | refused when clock() - start >= maxWallMs (maxWallMs > 0) |
| cancel | every later reservation refused (orch.parallel.cancelled) |
| settle | reserved -> used: reported tokens, or the reservation when unknown |

## Digest

SHA-256 over canonical JSON: base token, per job {key, outcome, resultHash, overlapCells, conflictWith, findings,
errorCode}, merged envelope content hash (or null), baseMoved.
