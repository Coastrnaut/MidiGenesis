# Contract: backend options (MG-1215)

| Option | Commands | Values | Errors (exit) |
|---|---|---|---|
| `--backend` | every command with common options | `api` (default) \| `cli` | `real.backend_invalid` (2); `cli` outside fullsong/aisong `real.backend_unsupported` (2) |
| `--cli-program` | fullsong, aisong | path | missing/not a file on a CLI run: `real.cli_program` (2); with api: `real.backend_options` (2) |
| `--cli-version` | fullsong, aisong | text | missing on a CLI run: `real.cli_version` (2) |
| `--cli-program-args`, `--cli-loop-program`, `--cli-loop-program-args`, `--cli-bridge-program`, `--cli-bridge-args` | fullsong, aisong | comma list / path | without `--mock yes`: 2 |
| `--loop-turn-budget` | fullsong, aisong | 1..32 | out of range: 2 |
| CLI with `--share`, `--key-file`, `--key-ring-ledger` | | | `real.backend_options` (2) |
| auth preflight | CLI runs | | `cli.api_key_env` (3), names only |

`mg_real_run tool-bridge --pipe NAME`: serves the MCP bridge on stdio (MG-1210); exit 2 on bad arguments, 3 when the
pipe cannot be used; no authorization, share or chain.

Stdout: `backend: api|cli` before the first send; CLI runs also print the preflight line.
