# Data model: MG-558 Crash before dispatch

Test-only entities; no schema or product data change.

## Crash fingerprint (JSON, `fault_oracle.h`)

| Field | Meaning |
|---|---|
| `persistence` | the MG-356 persistence fingerprint: heads, main revision id and token, undo/redo depth, sessions, tasks, attempts (state), proposals, decision count, stored candidates |
| `versions` | number of versions on main (history length) |
| `locks` | lock summary JSON of the main head |
| `lockedNotes` | canonical JSON of the locked track's notes |
| `accountedMicros` | accounted budget of the request session (journal + ledger) |
| `ledgerRequests` | requests charged in the ledger |

## Kill points

| Id | Last acknowledged write | Expected after studio reopen |
|---|---|---|
| K1 `after-intent` | journal intent + linked ledger reservation | attempt `intent` -> outcome never_sent, choices send/abandon |
| K2 `after-dispatch-mark` | journal dispatch mark | attempt uncertain, task uncertain, choices retry/abandon |
| K3 `in-pipeline-before-transport` | ledger dispatch mark inside the chain | as K2; ledger attempt still open, charged at reservation |

## Child output lines

- `ACK <json>`: acknowledged fingerprint and ids (`attempt`, `session`, `task`, `reservation`, `label`).
- `READY <point> <json>`: same, then the child blocks until killed.
- Exit code 9: the child terminated itself at the point.
