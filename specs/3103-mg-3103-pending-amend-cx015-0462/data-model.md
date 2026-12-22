# Data model: MG-3103

**Turn record** (report key `turns[]`, unchanged shape): `turn` (1-based), `kind` ("first" | "repair"), `accepted`,
`diagnostics` (every error, formatted), `diagnostic_count`.

Rules checked on reading (FR-002), per cell with turns:
1. `diagnostics.size() == diagnostic_count`.
2. `turn` of the i-th entry is i (1, 2, ...).
3. `kind` is "first" for turn 1 and "repair" for every later turn.
4. Only the last turn may be accepted.
5. A turn that is not accepted has `diagnostic_count >= 1`; an accepted turn has 0.
