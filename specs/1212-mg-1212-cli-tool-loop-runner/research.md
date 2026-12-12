# Research: MG-1212

## R1 Invoker seam
- Decision: `class CliInvoker { virtual CliRun run(const CliInvocation&, const std::function<void()>& pump) = 0; }`.
  `ProcessCliInvoker` uses QProcess with a wall-clock limit, calls `pump()` between reads (host server poll) and kills
  only its own child. Group A's MG-1206 invoker replaces it later behind the same seam.
- Alternatives: run the host on a thread; rejected (QLocalServer in one thread with explicit polling is simpler).

## R2 Stream mapping (gap analysis 2.2)
- system/init: `session_id`, `model`, `tools` (session-start list for the census), `claude_code_version` if present.
- assistant: `message.id` (turn count), `message.model` (swap check), `message.content` text / tool_use.
- user: tool_result blocks (transcript only; the host record is the source of truth).
- result: `subtype` success | error_max_turns | error_during_execution, `is_error`, `result`, `num_turns`, `usage`,
  `total_cost_usd` (cost_estimate_usd, label "estimate: subscription use, not billed per token").
- no result line -> cli.uncertain.

## R3 Final turn
- Decision: on error_max_turns with `finalTurnWithoutTools`, one more process: `--resume <session> --max-turns 1`,
  without `--mcp-config`/`--allowedTools`; its result text is the final text; `finalTurn` Answered / Invalid.

## R4 Budget
- Decision: `loop_turn_budget = clamp(opts.maxIterations, 1, 32)`; `apiLoopRecord(opts)` and `loopBudgetPair(a, b)`
  (comparable / `loop_turn_budget_mismatch`).

## R5 Fake script format
- `{"model":?, "session":"s1", "init_tools":? , "turns":[{"text":"..","calls":[{"name":"..","input":{}}]}], "final":"..",
  "no_result":false, "resume_final":".."}`; the fake honours `--max-turns`, emits error_max_turns when the script has more
  turns, and `resume_final` on `--resume`.
