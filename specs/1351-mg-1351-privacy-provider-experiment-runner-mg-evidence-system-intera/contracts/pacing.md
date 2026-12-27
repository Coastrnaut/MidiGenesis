# Contract: `mg_evidence pacing wait|check` (MG-1351)

```text
mg_evidence pacing wait --now UTC --input-tokens N [--requests-remaining N --tokens-remaining N --reset UTC] [--json]
mg_evidence pacing check --wire FILE [--mock yes|no] [--json]
```

wait: the three snapshot options come together or not at all (exit 2 otherwise); invalid UTC or a reset more than
24 h after now: exit 7 `evidence.pacing.time`; else exit 0 and `pacing wait: wait_ms=<n> basis=<basis>`.

check: `refusedPath` (exit 7), read (exit 3), damaged (exit 7 `evidence.pacing.damaged`); exit 0
`pacing check: pass waits_needed=<n>` or `pacing check: not_recorded`; exit 5
`pacing check: fail evidence.pacing.skipped position=<i> short_ms=<n>`.

`--json`: schema `mg.evidence.pacing/1`. Neither command reads a clock, sleeps or sends anything.
