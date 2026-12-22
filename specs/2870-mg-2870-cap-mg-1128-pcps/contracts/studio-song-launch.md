# Contract: `studio song create` and `studio song status` additions (MG-2870)

- create, outcome `would_send` (`--dry-run`): `prerequisites` [Prerequisite x4]. Exit 0.
- create, consent refusal (exit 8) or budget refusal (exit 9) at the plan request: error result `prerequisites`.
- create, plan refused after the repair turn (exit as before, `studio.song.plan`): error result `refused_plan`, `retained`; with
  `--fallback offline` the result also carries `refused_plan`.
- status: `refused_plan` when the flow record holds one.
