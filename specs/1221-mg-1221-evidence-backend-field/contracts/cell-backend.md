# Contract: mg.evidence.cell_backend/1 (MG-1221)

One JSON object per line. Unknown fields are ignored; secret-like top-level names (lower-cased name contains `api_key`,
`apikey`, `auth_token`, `access_token`, `authorization`, `credential`, `password` or `secret`) are refused (`backend_fields.secret_field`, value never printed).

| Field | Backends | Rule | Code when wrong |
|---|---|---|---|
| `cell_id` | both | non-empty text | missing |
| `attempt` | both | integer >= 1 | range |
| `backend` | both | `api` or `cli` | missing / unknown_backend |
| `mock` | both | boolean | missing |
| `requested_model` | both | non-empty text | missing |
| `loop_turn_budget` | both | integer 1..32 (research C1, MG-1212 FR-004) | range |
| `turns_counted_by` | both | equals `backend` | mismatch |
| `cli_version` | cli | non-empty text; `not_reported` only when `mock` is true (Q5) | missing / cli_version_unreported |
| `cli_binary_sha256` | cli | 64 lower-case hex | missing / format |
| `host` | cli | non-empty text (Q2) | missing |
| `auth_mode` | cli | `subscription` (Q2) | mismatch |
| `isolation_flags` | cli | object with `tools_off`, `strict_mcp_config`, `permission_mode`, `no_session_persistence`, `disable_claude_mds`, `disable_auto_memory`, `setting_sources`, `disable_all_hooks`, `disable_slash_commands`, `disallowed_tools` (Q8, v2 §3) | missing / isolation_incomplete |
| `cannot_match` | cli | list holding `sampling_not_controlled`, `cli_system_prompt_wraps`, `tools_over_mcp`, `rerun_not_reproducible` (v2 §4) | missing / cannot_match_incomplete |
| `cost_basis` | cli | `estimate_subscription` | mismatch |
| `transcript_sha256` | cli | 64 lower-case hex (Q7) | missing / format |
| `transcript_path` | cli, optional | relative, starts with `out/` (Q7) | transcript_outside_out |

An API cell carrying any CLI-only field: `backend_fields.api_has_cli_field`. Duplicate (`cell_id`, `attempt`):
`backend_fields.duplicate`. Empty file: `backend_fields.empty`. Non-object line: `backend_fields.parse`.

## Command

`mg_evidence backend-fields --in FILE [--out FILE] [--json]`

- exit 0: all cells valid; text `backend-fields: ok cells=N api=A cli=C`; with `--out` the canonical report
  `mg.evidence.backend_fields_report/1`.
- exit 7: refused, error code `backend_fields.<detail>`, message `line L cell <id>: <field>: <reason>`; no report.
- exit 2 usage, exit 3 unreadable input.
