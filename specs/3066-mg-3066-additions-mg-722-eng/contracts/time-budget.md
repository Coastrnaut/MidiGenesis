# Contract: `studio validity metamorphic --max-seconds N` (MG-3066)

- `--max-seconds N` (request parameter `max_seconds`): N a whole number 0..86400; otherwise `studio.usage.max_seconds`, exit 2.
- Before each metric x relation pair starts, the elapsed seconds since the census began are compared with N. When
  elapsed >= N, that pair and every later pair are not run; each is listed in `result.skipped` as
  `{"metric", "relation", "reason": "time_budget"}` in run order.
- `result.time_budget = {"max_seconds": N, "stopped": bool, "pairs_not_run": int}` is present only with the option.
- Outcome: `violations` if any violation; otherwise `incomplete` if any pair was not run for the budget; otherwise as before.
- Exit 0 for every completed census (MG-722 rule). Without the option the output is byte-identical to MG-722.
