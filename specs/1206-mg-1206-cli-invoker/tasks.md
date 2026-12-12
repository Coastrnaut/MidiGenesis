# Tasks: MG-1206 CLI invoker

**Input**: specs/1206-mg-1206-cli-invoker/ (plan.md, spec.md, research.md, data-model.md, contracts/command-line.md)

Tests are the ledger acceptance and are written first.

## Phase 1: Setup

- [X] T001 Add the declarations to include/midigenesis/ai/claude_cli.h: CliOptionalSupport {maxTurns, effort}, CliInvocation (model "full id, starts claude-", systemPrompt "<= 24,000 bytes", maxTurns "0 = none", effort "\"\" or low|medium|high|xhigh|max", allowedTools "mcp__<server>__<tool>", mcpConfigPath, support), CliArgs {args, maxTurnsControl, effortControl}, buildCliArgs, isCredentialVariable, cliIsolationVariables, buildCliEnvironment
- [X] T002 Add include/midigenesis/qt/claude_cli.h: ClaudeCliConfig (program, programPrefixArgs, workRoot, timeoutMs 600000, idleTimeoutMs 120000, maxOutputTokens, extraEnv, transcriptDir, transcriptName, environmentSource), CliRunEnd, CliRunResult (FR-008 fields), runClaudeCli(config, invocation, stdinText, cancel flag)

## Phase 2: Foundational

- [X] T003 Implement src/ai/provider/claude_cli_args.cpp: command line in the contract order; refusals cli.bare_refused, cli.model_invalid, cli.effort_invalid, cli.prompt_too_long, cli.tool_name_invalid; never --max-budget-usd/--fallback-model/--dangerously-skip-permissions; credential-name rule of FR-005; allow-list of FR-004 compared by upper-cased name; isolation variables CLAUDE_CODE_DISABLE_NONESSENTIAL_TRAFFIC=1, CLAUDE_CODE_DISABLE_CLAUDE_MDS=1, CLAUDE_CODE_DISABLE_AUTO_MEMORY=1, DISABLE_AUTOUPDATER=1; CLAUDE_CODE_MAX_OUTPUT_TOKENS when > 0; extras filtered

## Phase 3: User Story 1 - isolated bounded run (P1)

- [X] T004 [US1] Write tests in tests/qt/test_claude_cli_invoker.cpp: argument equality with the fake's record and the reported command line; required isolation flags present and in order; no --bare; credential variables (ANTHROPIC_API_KEY, ANTHROPIC_BASE_URL, ANTHROPIC_AUTH_TOKEN, AWS_SECRET_ACCESS_KEY, CLAUDE_CODE_USE_BEDROCK, MY_SERVICE_TOKEN... via environmentSource) absent from the child; isolation variables present; allow-listed PATH present; unrelated variable absent; cell folder outside the repository, empty at start (the fake records it) and removed after; stdin prompt length equals the prompt
- [X] T005 [US1] Implement src/qt/claude_cli.cpp runClaudeCli: build args (refusal = no start), make the cell folder under workRoot or the system temp folder (refuse cli.cwd_in_repo when it or a parent holds .git), QProcess with the built environment, write stdin and close it, read until finished
- [X] T006 [US1] Transcript: when transcriptDir is set, write the output bytes to transcriptDir/transcriptName and report its SHA-256; always report stdoutSha256

## Phase 4: User Story 2 - stop on limits and cancel (P1)

- [X] T007 [US2] Tests in tests/qt/test_claude_cli_invoker.cpp: hang with 1 s wall limit gives cli.timeout within 1.5 s keeping received lines; silent_hang with 1 s idle gives cli.idle_timeout; cancel from a timer thread gives cli.cancelled within 1 s; slow:300 with idle 1 s completes
- [X] T008 [US2] Implement the wait loop in src/qt/claude_cli.cpp: poll every 50 ms; wall clock, idle (reset by each output byte), 64 MiB size cap (cli.output_too_large), cancel flag; stop with kill() of the own child only

## Phase 5: User Story 3 - refusals (P2)

- [X] T009 [US3] Tests in tests/qt/test_claude_cli_invoker.cpp: alias model, effort "huge", 24,001-byte system prompt, tool name with a space, value containing --bare, missing program (cli.start_failed, no folder left), work root inside the repository (cli.cwd_in_repo), --max-turns passed only when supported (maxTurnsControl not_controlled_by_cli otherwise), --effort only when supported

## Phase 6: Polish

- [X] T010 Build through the build token; run `^test_claude_cli_(flags|invoker)$` and `^(governance|docs)\.` through the test token; fix findings
- [X] T011 Confirm no credential path string and no 64-hex literal in the new files; mg_core still Qt-free

## Dependencies

T001-T003 before US phases; US2 and US3 extend the same runner/test file (sequential).

## Implementation strategy

MVP = US1 + US2 (ledger acceptance: exact args, timeout, cancel, no --bare); US3 refusals follow.

Note (2026-12-11, MG-1209 in the same group): the T004 planted-variable case now plants only non-auth credential names
(AWS_SECRET_ACCESS_KEY, MY_SERVICE_TOKEN_SECRET, OPENAI_API_KEY, GITHUB_API_KEY); Claude Code auth variables are refused
before the start by the MG-1209 preflight (tests/qt/test_claude_cli_preflight.cpp), and a missing program is refused as
`cli.binary_unreadable` by the preflight's program hash before the start (T009 case updated; still no folder left).

## Phase 7: Convergence

- [X] T012 Align US3/AC3 and FR-011 in specs/1206-mg-1206-cli-invoker/spec.md with the MG-1209 preflight (missing program refused as `cli.binary_unreadable` before the start; `cli.start_failed` kept for a program that exists but cannot start) per US3/AC3, FR-011 (contradicts)
