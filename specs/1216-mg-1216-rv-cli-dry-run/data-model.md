# Data model: MG-1216

dry-run.json (mg.real.dry_run/1) additions for CLI runs:
- `backend: "cli"`, `cli_plan` {`single_turn` {argv, max_turns_control, effort_control}, `loop` {argv_template, bridge
  {program, args}, mcp_server} (only with tool loops), `isolation`, `preflight`, `flag_support`, `cli_version`,
  `binary_sha256`, `estimate_basis: "api_prices_worst_case"`}
- per cell: `max_turns`, `output_cap_tokens`, `timeout_seconds`, `processes`, `worst_usd`, `tools` (loop cells)
- `caps` {`note`}
