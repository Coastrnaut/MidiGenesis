# Data model: MG-1206

- **CliOptionalSupport**: `maxTurns` (bool), `effort` (bool) - from the MG-1205 flag report (`mayPass`).
- **CliInvocation**: `model` (full id, starts `claude-`), `systemPrompt` (<= 24,000 bytes), `maxTurns` (int, 0 = none),
  `effort` ("" or low|medium|high|xhigh|max), `allowedTools` (names `mcp__<server>__<tool>`), `mcpConfigPath` (may be
  empty), `support` (CliOptionalSupport).
- **ClaudeCliConfig** (service layer): `program`, `programPrefixArgs` (test seam: the fake's runner program name),
  `workRoot`, `timeoutMs` (default 600000), `idleTimeoutMs` (default 120000), `maxOutputTokens` (0 = not set),
  `extraEnv` (name -> value; credential-named and isolation names dropped), `transcriptDir`, `transcriptName`,
  `environmentSource` (test seam returning the parent environment; default the process environment).
- **CliRunResult**: `started`, `exitCode`, `end` (exited | timeout | idle_timeout | cancelled | output_too_large |
  start_failed | refused), `failure` (ProviderFailure, kind None when exited), `out` (bytes), `elapsedMs`, `args`,
  `envNames`, `cellFolder`, `maxTurnsControl` (passed | not_controlled_by_cli | not_requested), `effortControl`,
  `transcriptPath`, `transcriptSha256`, `stdoutSha256`.
