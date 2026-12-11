# Contract: mg_repo_check cli-auth (MG-1223)

`mg_repo_check cli-auth [--root DIR] [--files LIST] [--self-test]`

- Output per defect: `DEFECT <file>:<line> <rule>: <hint>`; exit 1 when any.
- Clean: `cli-auth: OK files=N`, exit 0.
- `--self-test`: `cli-auth self-test: OK` (exit 0) or `FAIL cli-auth/<case>: ...` lines (exit 1).

Rules (per line, comment lines `//`, `#`, `*` and lines with `cli-auth: allow <reason>` skipped):

| Rule | C++ / header | Shell (`.sh`) |
|---|---|---|
| `bare_passed` | `"--bare"` or `"--bare=` with one of `push_back(`, `emplace_back(`, `append(`, `<<`, `+=`, `insert(`, `args.`, `argv`, unless the line holds `== "--bare"` or `!= "--bare"` (a guard) | the word `--bare` |
| `api_key_read` | an API-key name with one of `getenv(`, `qgetenv(`, `qEnvironmentVariable(`, `.value(`, `insert(`, `setenv(`, `putenv(`, `env[`, `environment[` | an API-key name with `$`, `export ` or `=` |
| `credential_file` | `.credentials.json` | same |
| `allow_without_reason` | `cli-auth: allow` with no text after it | same |

API-key names: `ANTHROPIC_API_KEY`, `ANTHROPIC_AUTH_TOKEN`, `CLAUDE_CODE_OAUTH_TOKEN`, `AWS_BEARER_TOKEN_BEDROCK`, and
any word starting `ANTHROPIC_` and ending `_KEY` or `_TOKEN`.

CTest: `governance.r8_cli_auth_selftest` (`--self-test`), `governance.r8_cli_auth` (real tree), label `governance`.
