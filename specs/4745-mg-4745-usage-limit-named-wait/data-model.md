# Data Model: MG-4745

No new stored field. Existing ones, with their rule here:

| Field | Rule |
|---|---|
| `code` | `cli.session_limit`, `cli.weekly_limit`, `cli.model_limit`, `cli.credit_limit` or `cli.usage_limit` in all cases of the table in spec.md |
| `limit` | as in MG-4047: `kind`, `source`, `words`, `model`, `reset_text`, `resets_at` |
| `limit_text` | `{incomplete: true, files: [...]}`, every file with text |
| `next_action` | text of `limitAdvice`; holds no rerun command |

Shown only, not stored, for an old record: `note` in the JSON lines of `factory status` and `factory watch`, and `limit_recorded_as` with the older code.
