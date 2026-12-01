# Data model: MG-403

| Entity | Fields | Rules |
|---|---|---|
| Theme choice | `system` / `light` / `dark` / `high-contrast` in setting `ui/theme` | unknown -> system; per-user view preference |
| Resolved theme | light / dark / high-contrast | system: high contrast if the Windows high-contrast flag is on, else dark if the colour scheme is dark, else light |
| Semantic icon | id, meaning, file, shapes (points, closed, filled, stroked, width, dash) | parsed from embedded MG-312 files; 16x16 grid; subset only |
| Icon use | control or status id -> icon id | every use keeps its text; `saved`, `saved_to_file` -> saved; `saving`; `not_saved` -> not-saved; `save_failed` -> save-failed; `read_only` -> lock; `no_changes` -> none |
