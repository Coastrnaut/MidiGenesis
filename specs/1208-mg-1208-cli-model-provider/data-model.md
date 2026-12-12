# Data Model: MG-1208

## ClaudeCodeCliConfig
| field | rule |
|---|---|
| run (ClaudeCliConfig) | MG-1206 run settings (program, limits, transcript folder) |
| model | pinned full id `claude-...` |
| maxTokens | plan output limit (passed as CLAUDE_CODE_MAX_OUTPUT_TOKENS when > 0) |
| maxTurns | per-cell turn cap (Q3); 0 = none |
| effort | "" or low..max |
| support | optional flag support from the MG-1205 report |
| consent | ConsentCheck; empty or false -> consent.required |
| fake | true for the fake claude (mock) |
| authMode, cliVersion, binarySha256 | filled by the MG-1209 preflight |

## CliCellRecord (`mg.claude_cli.cell_record/1`)
backend "cli", arm_backend "cli", mock, cli_version, auth_mode, binary_sha256, isolation {flags[], variables[]},
argv_sha256, stdout_sha256, transcript_sha256, transcript_file, run_end, exit_code, elapsed_ms, max_turns_control,
effort_control, void, attempt (1), switched_from (""), failure_code, stream (MG-1207 record).
