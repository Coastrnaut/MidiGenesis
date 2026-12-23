# Data model

Nothing new is stored.

**Row of the table** (`tests/governance/dispositions.json`): `test`, `invariant`, `consumers`, `mutation_group`, `disposition`, `reason`. The rows
`governance.r8_dispositions` and `governance.r8_dispositions_selftest` get:

- `invariant`: begins with "Not run since 2026-12-15:"
- `disposition`: `retire-candidate` (the nearest value the format allows; there is none for "retired")
- `reason`: retired on purpose, date, commit, nothing replaced it, and that `consumers` are the ones it had until then
