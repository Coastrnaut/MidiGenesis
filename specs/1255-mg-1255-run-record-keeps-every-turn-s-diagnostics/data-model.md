# Data model (MG-1255)

- TurnRecord: `turn` (1-based int), `kind` ("first" | "repair"), `accepted` (bool), `diagnostics` (array of strings, <= 100,
  formatted error lines as in `error`), `diagnostic_count` (int, total errors before the cap).
- Cell (model-arm only): `turns` array of TurnRecord in answer order. Invariants: turns.size() == repairs + 1 when the
  arm returned a plan answer for each request; last turn accepted iff the cell has no error; an accepted turn has 0
  diagnostics.
- Unchanged: `error`, `repairs`, `requests`, `stop_reasons`, repair message text.
