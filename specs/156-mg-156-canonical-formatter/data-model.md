# Data model: MG-156

- **FormatResult**: `text` (optional output), `diagnostics`, `ok()`.
- **OutputForm**: `Text` | `Json`.
- **MigrationStep**: `from` int, `to` int (= from + 1), `name`, transformation (Json → Json, adding note diagnostics).
- **MigrationRegistry**: ordered steps; `builtin()` = { 0 → 1 `round1_song_plan_to_mgl1` }.
- **MigrationResult**: `json` (current version, when ok), `fromVersion`, `applied` step names, `diagnostics`.
- **Legacy plan (version 0)**: object without `mgl_version` containing `genre`, `tempo`, `sections`, `tracks` (round-1 song plan).
