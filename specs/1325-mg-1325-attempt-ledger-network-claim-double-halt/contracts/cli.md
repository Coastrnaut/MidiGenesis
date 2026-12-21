# Contract: attempt-ledger network claim and double halt (MG-1325)

`mg_evidence attempt-ledger append ... [--network none [--egress-capture FILE]]`

| Input | Result |
|---|---|
| no --network | line as before |
| --network none, no capture | `"network":"declared_none"` |
| --network none, capture all 0 | `"network":"observed_none","capture_sha256":"<hex>"` |
| capture with a counter > 0 | refused 7 `evidence.attempt_ledger.egress_observed`, nothing written |
| capture unreadable/malformed | refused 7 `evidence.attempt_ledger.capture` |
| --network other than none | usage 2 |
| attempt above the second halted one (>= 3 after spend_refusal at 1 and 2) | refused 7 `evidence.attempt_ledger.double_halt` |

`attempt-ledger list`: JSON `double_halts` (array of cells); text adds `double halt: <cell>` lines.
Reader: `network` other than the two labels, or observed_none without a 64-hex hash -> 7 `evidence.attempt_ledger.damaged`.
