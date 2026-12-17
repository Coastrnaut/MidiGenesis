# Contract: `midigenesis factory` / `midigenesis_ws factory`

```
factory plan    --arm ARM.json --pool POOL.json --run DIR [--pilot N]
factory run     --arm ARM.json --pool POOL.json --run DIR [--jobs 1..16] [--cap-cells N] [--dry-run] [--claude PATH]
factory rerun   --arm ARM.json --pool POOL.json --run DIR --cell N [--claude PATH]
factory release --run DIR --author NAME
factory usage   --run DIR --five-hour P --weekly P
factory consent --run DIR --outbound-sha256 SHA
factory status|pause|resume|stop --run DIR [--json]
```

Exit: 0 every cell has an outcome; 3 a cell uncertain or failed; 4 paused; 5 stopped; 2 refused (usage or a refusal
code on stderr as `{"error":{"code","message"}}`); 7 route not available in this host.

Refusal and pause codes: `factory.arm`, `factory.pool`, `factory.mixed`, `factory.route_unavailable`,
`consent.required`, `factory.usage_unknown`, `factory.usage_stale`, `cli.usage.five_hour_pause`,
`cli.usage.weekly_stop`, `factory.spend_refusal`, `factory.rate_limited`, `factory.pause_file`, `factory.stop_file`,
`factory.cap`, `factory.pilot_hold`, `factory.seam_unresolved`, `factory.uncertain`, `factory.rerun`.

stdout: one JSON line per finished attempt (`cell`, `attempt`, `state`, `code`), then one status line.
