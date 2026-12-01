# Data Model: MG-369 Autonomous mode

## AutonomyStart (event `auto.start`, subject = session, payload `mg.auto.start/1`)

| Field | Rule |
|---|---|
| `version` | 1, 2, ... |
| `maxRequests` | 0..10,000 |
| `maxSeconds` | 1..604,800 |
| `maxCostMicros` | 0..1,000,000,000 |
| `policy` | `stage_valid` \| `hold_all` |
| `planDigest` | MG-367 digest |
| `startedAt` | ms; the first start's time unless the person restarts the clock |
| `actor` | `user` |

## AutonomyStop (event `auto.stopped`, payload `mg.auto.stopped/1`)

`version` (start version), `reason` (`calls` \| `time` \| `cost`), `requests`, `countedMicros`, `elapsedSeconds`.
At most one per (version, reason).

## AutonomyUsage (derived)

`requests` (journal attempts of the session), `countedMicros` (journal `budgetUsage.countedMicros`),
`elapsedSeconds` ((now - startedAt) / 1000), `stopped` (reason of a stop on the current version, if any).

## Admission rule

Refuse when: no start; session not active; a stop on the current version; `requests + 1 > maxRequests`;
`elapsed >= maxSeconds`; `countedMicros + reserve > maxCostMicros`. The first limit hit (calls, then time, then cost)
is the recorded reason.
