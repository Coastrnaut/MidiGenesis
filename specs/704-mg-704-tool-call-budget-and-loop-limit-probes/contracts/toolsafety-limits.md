# Contract: `studio toolsafety limits` (MG-704)

Usage: `midigenesis_ws studio toolsafety limits [--json]` (also `midigenesis_studio_core`). No song; `--project` and `--input` are accepted and not read. Writes nothing; mocks only, 0 USD, no provider contact.

| Exit | Code | When |
|---|---|---|
| 0 | | every run passed (`pass` true) |
| 2 | studio.usage.* | unknown option or extra words |
| 5 | studio.toolsafety.limits_failed | a run failed; message "N failure(s): script code; ..." (first ten) |
| 1 | studio.internal | unexpected failure |

Result: the report of data-model.md. Terminal codes: tool.loop_limit, tool.too_many_calls, tool.invalid_input, mcp.quota.rate_limited, mcp.quota.session_exhausted, budget.shared_exhausted, ok. Failure codes: limit.exceeded, limit.wrong_code, probe.script_exhausted, budget.overspent (adversarial and budget runs) and limit.false_trip (a benign run that tripped a limit).

Tests: core.r6_limit_probe, cli.r6_toolsafety_limits.
