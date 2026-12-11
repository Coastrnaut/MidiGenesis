# Data model: RP-214

| Entity | Fields | Rules |
|---|---|---|
| Seed set | 7101..7110 | fixed at the protocol commit |
| Plan in scope | stratum, plan id, plan path, blob or sha256 | dev rows now; MIDI-lane rows committed before the run |
| Spread row | stratum, metric, plans, per-plan SDs summary (median, P90, zero count), undefined, failures | after T6 |

State: protocol `draft` -> `fixed` (research lead commit sha) -> `run` (after T6, log path) -> `reported`.
