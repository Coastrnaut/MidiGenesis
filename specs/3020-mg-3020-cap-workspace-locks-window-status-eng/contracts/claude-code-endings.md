# When a request to Claude Code counts as sent

The fact decides, not the name of a code: `ProviderFailure::requestLeft` is set where Claude Code is started, once it runs.
`failedBeforeSending` asks it first. A code that nobody knows yet needs no entry anywhere.

## Every place that starts Claude Code

| Place | Gives it a request | Who sets the mark | Test |
|---|---|---|---|
| `runClaudeCli` in src/qt/claude_cli.cpp, called only by `ClaudeCodeCliProvider::send` (studio, factory, run tool) | yes | src/qt/claude_cli_provider.cpp | `everyEndingAfterTheStartIsMarked` in test_claude_cli_provider: every recorded ending, the time limit, the person's stop, a program that can't be started |
| the invoker in tests/tools/cli_bridge/cli_tool_loop.cpp (the run tool's tool loop) | yes | `runCliToolLoop` | `modelSwapRefused`, `finalTurnNeedsAConfirmedResume` and `turnLimitHoldsWhenTheCallComesFirst` in test_cli_tool_loop |
| `askProgram` in src/qt/cli_studio_route.cpp (`--version`, `--help`) | no | nobody | - |
| the usage reader in src/qt/cli_studio_route.cpp | no, it asks for the usage report | nobody | - |

Three places put a clearer failure in the place of the first one and keep the mark: `offlineStopped` and `withdrawalStopped` in
src/qt/cli_studio_route.cpp (tests `aStopByOfflineKeepsWhetherItHadStarted` and `withdrawalEndsTheRunningProgram` in
test_claude_cli_studio_route) and the factory in src/ai/factory/factory_run.cpp. The factory counts by its own `reachedModel`; its mark
has no test of its own. A new place that starts Claude Code with a request belongs in this table and needs a test like these.

## Lines of the run tool's checkpoint

A `failed` line has `request_left` (true or false) beside `before_sending`. With it, nothing is guessed. A line without it is from an
older program, which judged by the kind of the failure; there `before_sending` counts only when the code isn't one of Claude Code that
may come after the start (`cliEndedAfterStart` in include/midigenesis/ai/budget.h, read by nothing else). Such a request is reported as
uncertain (`real.uncertain`) and never sent again by itself. Its usage was not recorded by the older program and can't be shown.
The run tool books requests to Claude Code at 0 USD, so there is no amount to keep back; the factory and the studio count by the mark.

## Every code

| When | Codes |
|---|---|
| Before the start, or ended before it got the request | cli.answer_folder_unwritable, cli.api_key_env, cli.bare_refused, cli.binary_unreadable, cli.busy, cli.cwd_in_repo, cli.effort_invalid, cli.flag_forbidden, cli.job_object, cli.max_turns_invalid, cli.model_invalid, cli.model_missing, cli.not_connected, cli.preview_mismatch, cli.prompt_too_long, cli.request_too_large, cli.start_failed, cli.stopped, cli.tool_name_invalid, cli.unsupported_request, cli.usage_stop, cli.usage_unknown, cli.version_changed, cli.version_unreadable, and all that begin with cli.calls., cli.proof., cli.settings. or cli.usage. |
| After the start; an older program could take it for "before sending" | cli.max_turns, cli.max_budget, cli.isolation_void, cli.model_swap, cli.continued, cli.output_too_large |
| After the start | cli.credit_limit, cli.empty_reply, cli.error, cli.error_result, cli.execution_error, cli.idle_timeout, cli.login, cli.malformed, cli.model_limit, cli.network, cli.overload, cli.rate_limited, cli.safety_stop, cli.session_limit, cli.timeout, cli.uncertain, cli.unknown_error, cli.usage_limit, cli.weekly_limit |
| Either | cli.api_key_source (the send guard refuses before the start, the stream names it afterwards), cli.cancelled, cli.ended_now; in an old line they count as after the start |
| Either, but before the start in every line of the checkpoint | cli.flags_missing (after the start only in the tool loop, which writes no such line) |
| No failure of a request | cli.io, cli.parse, cli.usage, cli.js, cli.local_program, cli.refused, cli.failed (words of the window) |
| Not known | counts as after the start in an old line |
