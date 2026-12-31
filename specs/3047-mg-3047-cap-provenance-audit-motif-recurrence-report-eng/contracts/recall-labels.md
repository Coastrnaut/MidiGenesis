# Contract: recall labels in mg.hook_recurrence/1

- `studio melody recurrence --input SONG --params {"recall": true} --json` adds the fields of data-model.md; schema name unchanged (additive, opt-in).
- `recall` not a boolean: `studio.usage.params`, exit 2.
- Without `recall`: output byte-identical. Read-only, offline.
- `changes` names at most one speed: `quarter_speed`, `half_speed`, `double_speed` or `four_times_speed`.
