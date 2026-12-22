# Data model (MG-2826)

- RoleRunSummary: `lines` (strings, run order), `all_roles_model_written` (bool), `text` (string).
- WorkRecord: `roles` [{`role`, `stage`, `class` (requested|optional), `ran` (bool)}], `optional_skipped` [role], `requested_not_run` [role].
- LimitArm (input): output limit (int > 0), request hash (string), outcomes, song after.
- PairedComparison: `arms` [{`output_limit`, `request_hash`, `truncated_roles`, `fallback_roles`, `notes_added`, `notes_removed`,
  `by_track` [{`track`, `added`, `removed`}]}] (smaller limit first).
