# Contract: CLI loop record (MG-1212)

```json
{
  "backend": "cli", "mock": true,
  "loop_turn_budget": 8, "turns_counted_by": "cli", "turns_used": 3, "num_turns_reported": 3,
  "model": "claude-opus-5-5", "cli_version": "<reported or not_reported>", "session_id": "<id>",
  "argv": ["-p", "--output-format", "stream-json", "--verbose", "--model", "claude-opus-5-5", "--max-turns", "8",
           "--mcp-config", "<temp>/mcp.json", "--strict-mcp-config", "--allowedTools", "mcp__mgcell__read_track", "..."],
  "prompt_sha256": "<hex>",
  "stop": "end_turn | limit_reached | error | uncertain | timeout | start_failed | model_swap | host_stop",
  "final_turn": "none | resumed_without_tools | not_sent",
  "cost_estimate_usd": 0.0, "cost_basis": "estimate_subscription",
  "census": { "...": "MG-1213 record" },
  "divergences": {"strict": "...", "per_turn_call_limit": "...", "turn_counting": "cli", "final_turn": "resume",
                  "transcript": "per loop, not turn-replayable"}
}
```

API side: `{"backend":"api","loop_turn_budget":N,"turns_counted_by":"api"}`. Pair check:
`{"comparable":false,"flag":"loop_turn_budget_mismatch","api":2,"cli":40}` or `{"comparable":true}`.
