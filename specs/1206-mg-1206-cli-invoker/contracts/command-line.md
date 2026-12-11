# Contract: CLI command line and child environment (MG-1206)

Order (FR-001):

```text
-p --output-format stream-json --verbose --include-hook-events --model <id> --tools ""
--setting-sources project,local --settings {"disableAllHooks":true} --disable-slash-commands
--disallowedTools Skill,Agent --permission-mode dontAsk --no-session-persistence --strict-mcp-config
[--mcp-config <file>] [--allowedTools <a,b>] [--max-turns <N>] [--effort <level>] [--system-prompt <text>]
```

Never: `--bare`, `--max-budget-usd`, `--fallback-model`, `--dangerously-skip-permissions`,
`--allow-dangerously-skip-permissions`.

Child environment = allow-listed inherited variables (FR-004) + isolation variables + optional
`CLAUDE_CODE_MAX_OUTPUT_TOKENS` + filtered extras. Credential-named variables (FR-005) never.

Failure codes: cli.bare_refused, cli.model_invalid, cli.effort_invalid, cli.prompt_too_long, cli.tool_name_invalid,
cli.cwd_in_repo, cli.start_failed, cli.timeout, cli.idle_timeout, cli.cancelled, cli.output_too_large.
