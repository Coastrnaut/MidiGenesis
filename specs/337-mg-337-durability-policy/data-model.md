# Data model: MG-337 Durability policy

No schema migration. One new event kind in the existing `events` table.

## EffectiveModes (core, in memory)

| Field | Type | Source |
|---|---|---|
| sqliteVersion | text | `SELECT sqlite_version()` |
| journalMode | text (lowercase) | `PRAGMA journal_mode` |
| synchronous | int 0..3 | `PRAGMA synchronous` |
| foreignKeys | bool | `PRAGMA foreign_keys` |
| readOnly | bool | open option |

## DurabilityReport

| Field | Values |
|---|---|
| modes | EffectiveModes |
| cls | `durable`, `fallback`, `read_only`, `refused` |
| warnings | subset of `network_location` |
| refusal | Error (`ws.store.durability` or `ws.store.pragma`) when cls = refused |

Validation: writable + cls refused → open fails; fallback requires the explicit option.

## Event `durability.verified`

`events` row: `kind = "durability.verified"`, `subject = NULL`, payload JSON (< 16 KiB):
`{"actor":"system","class":"durable","engine":"3.53.0","foreign_keys":true,"journal_mode":"wal","synchronous":2,"warnings":[]}`.
Never contains the database path.

## SaveTracker state machine

```
clean --markPending--> pending --beginSave--> saving --committed(token)--> saved
any   --failed(err)--> failed (sticky)        failed --committed(token)--> saved
saved --markPending--> pending                 failed --markPending/beginSave--> stays failed (sticky), saving flag set
```
`criticalPersistenceAvailable()` = state != failed. `failures` counts failed() calls.
