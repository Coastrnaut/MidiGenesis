# Data model: MG-1221

See [contracts/cell-backend.md](contracts/cell-backend.md) for the field table.

- **CellRecord**: `cell_id`, `attempt`, `backend`, `mock`, `requested_model`, `loop_turn_budget`, `turns_counted_by`;
  CLI only: `cli_version`, `cli_binary_sha256`, `host`, `auth_mode`, `isolation_flags{10 items}`, `cannot_match[]`,
  `cost_basis`, `transcript_sha256`, optional `transcript_path`. Identity: (`cell_id`, `attempt`) unique in a file.
- **CellSet** (in memory): the records in input order plus counts per backend; consumed by MG-1222.
- **BackendFieldsReport**: `schema`, `cells[]` (cell_id, attempt, backend, mock, loop_turn_budget, cli_version?),
  `counts{api, cli}`.
