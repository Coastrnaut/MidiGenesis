# Contract: per-seed rows of `studio analyze --seeds` and `studio metrics --seeds` (MG-3299 AC-7)

Changes to docs/lab/engineering/rounds/round6/contracts/album-export-analyze.md, applied at implement:

- `result.seeds.realisations[]`, one row per listed seed, in the listed order:
  - realised: `{"seed": <n>, "score_hash": "<hash>"}` (as today)
  - not realised: `{"seed": <n>, "error": {"code": "<code>", "message": "<text>"}}`
- `result.seeds.failed`: the number of rows with `error`; present only when it is not zero.
- Statistics (`metrics[]`) use the realised seeds only.
- Exit and `ok`: 0 and true when at least one seed realised; when none did, the call fails as today with the first seed's error and no statistics.
- A run where every seed realises prints the same bytes as before MG-3299.
