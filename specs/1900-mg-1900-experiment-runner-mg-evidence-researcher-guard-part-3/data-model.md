# Data model: Composite ranking resists a one-metric hack (MG-1900)

## Candidate pool (`mg.evidence.composite_candidates/1`)

`{"schema": ..., "candidates": [{"id": text (1-200, unique), "metrics": {metric id: finite number | null}}]}`; 2 to 500
candidates; null = unknown.

## Weights (`mg.evidence.composite_weights/1`)

`{"schema": ..., "weights": {metric id: weight >= 0}, "targets": {metric id: number} (optional)}`; at least two positive
weights.

## Result (`mg.evidence.composite_rank/1`)

| Field | Meaning |
|---|---|
| profile | name (or `weights-file`), term count |
| rule | the ranking rule in words |
| candidates[] | id, rank, standing (robust wins), beats (ids), composite, coverage, composite_first_not_winner |
| order | ids in rank order (ties by id) |
| winner | the unique top id, or null |
| tied | the top group when there is no winner (else empty) |
| composite_first | the id with the strictly highest plain composite, or null |
