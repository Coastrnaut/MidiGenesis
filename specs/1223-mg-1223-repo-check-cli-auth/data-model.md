# Data model: MG-1223

- **Defect**: `file` (repo-relative), `line` (1-based), `rule` in {`bare_passed`, `api_key_read`, `credential_file`,
  `allow_without_reason`}.
- **Scope rule**: file name contains `claude_cli`, `cli_bridge`, `cli_lane`, `cli-lane`, `lane_switch`, or the path has a
  `cli_bridge/` folder; minus `tools/repo_check/` and `tests/repo_check/`.
