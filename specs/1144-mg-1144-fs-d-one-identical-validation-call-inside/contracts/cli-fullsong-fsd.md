# Contract: `mg_real_run fullsong` options added or tightened by FS-D

| Option | Values | Default | Invalid value |
|---|---|---|---|
| `--variant` | `plan_only`, `plan_feedback`, `tool_use`, `offline` | `plan_only` | stderr `fullsong: --variant must be one of plan_only, plan_feedback, tool_use, offline`, exit 2 |
| `--issue-text-sha256` | 64 lower-case hex digits | absent (hash recorded only in study mode) | stderr `fullsong: --issue-text-sha256 must be 64 lower-case hex digits`, exit 2 |
| `--check-draft-metric` | `yes`, `no` | `yes` | stderr `fullsong: --check-draft-metric must be yes or no`, exit 2 |

Order of checks: all three are validated before the output folder is created, any input is read, the key file is
opened or the provider chain is built; then the pinned hash is compared with `issueTextFormatSha256()` and a
mismatch prints `fullsong: issue-text format hash mismatch (build <hex>, pinned <hex>)` and exits 7 (refused, MG-1023
table). Every exit-2 (usage) and exit-7 (refused) path makes 0 sends (transport spy 0).

`plan_feedback` sends no `tools`; requests per attempt ≤ N (MG-1133 bound). `--check-draft-metric` affects only the
`window_check_draft` tool (offered with `--rich-tools yes` in `tool_use`); in other variants it is recorded only.
