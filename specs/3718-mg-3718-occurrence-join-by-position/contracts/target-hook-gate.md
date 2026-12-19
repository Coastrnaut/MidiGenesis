# Contract: target check hook gate

`midigenesis target check V1 V4 --rules R ... [--plan PLAN.json] [--hook-check LOCKCHECK.json | --hook-lock LOCK.json]`

1. `--hook-check` given: MG-3715 behaviour (record status and hook_return count).
2. Else a hook definition (`--hook-lock`, or the plan's `hook`): v1's hook notes matched against v4 by lane, onset and
   duration; any missing or re-pitched note fails `chart.gate.hook`.
3. Else: `chart.gate.hook` fails with detail "hook not measured"; CHART 0, verdict FAIL, exit 5.

Refusals (exit 3): `target.hook.invalid` (v1 not a chart, unknown or repeated id, id outside the lead lane, lock not over
v1's own sidecar, malformed lock). Usage (exit 2): both hook options; either with `target score`. Report `inputs` gains
`hook_lock` (sha256 or null).
