# Data model: MG-1212

- **CliRunnerOptions**: program, programArgs (leading), bridgeProgram, bridgeArgs (leading), model, mock (default true),
  wallClockMs (default 900000), extraArgs (isolation flags from MG-1215), extraEnv (test-only), systemPrompt hashing.
- **CliInvocation**: program, args, workingDir, env, stdinText, wallClockMs.
- **CliRun**: started, timedOut, exitCode, stdoutLines.
- **CliLoopOutcome**: result (ai::ToolLoopResult), record (Json, contracts/cli-loop-record.md).
