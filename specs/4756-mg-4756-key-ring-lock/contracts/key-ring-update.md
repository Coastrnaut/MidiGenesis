# Contract: one change to the key-ring record

`Result<KeyRingLedger> updateKeyRingLedger(path, change, options)`; options: `lockWait` (5 s), `save` and `putBack` (the fault switches of `platform::SaveOptions`, tests only)

Returns the record as saved. Errors, always with the lock released:

| Code | When | Exit code of `studio keys` | Record | Credential |
|---|---|---|---|---|
| `keyring.ledger_busy` (new) | the lock was not free in time, or this thread is inside an update | 3 (input/output) | unchanged | untouched |
| `keyring.lock_failed` (MG-5239) | the lock could not be made | 7 | unchanged | untouched |
| `keyring.ledger_read`, `keyring.ledger_corrupt` | the fresh read failed | 3, 4 as today | unchanged | untouched |
| the change's own code (`keyring.duplicate_label`, `keyring.unknown_label`, `keyring.cap_below_spent`, ...) | the change no longer applies | as today | unchanged | untouched |
| `keyring.spend_lowered` (new) | see data-model.md | 7 | unchanged | untouched |
| `keyring.change_invalid` (new) | the result would not be a valid record | 7 | unchanged | untouched |
| `keyring.ledger_write` | the save failed | 3 | unchanged | untouched |
| the vault's code (`cred.*`) | the credential step failed | as today | put back; if that fails, the message says so | taken back; if that fails, the message says so |
| `keyring.ledger_unconfirmed` (new) | the record was replaced, but the disk did not confirm it. The save itself says so; the record is not read again | 3 | in place | done as asked |

Two more codes come only from a paid session, which is not a `studio keys` command. After each of them nothing more is sent until the program is started again:

| Code | When | Record | Request |
|---|---|---|---|
| `keyring.ledger_changed` (MG-5239) | the file holds less than the session has seen: a key or an amount is missing | left as it is | not sent |
| `keyring.ledger_unsaved` | an earlier change of the session was not confirmed or could not be recorded | as that change left it | not sent |

A lock that is busy or can't be made before a request stops the run too: the request is not sent, and each later one is refused with the same code.

`Result<KeyRingLedger> addKeyToRing(path, vault, label, secret, cap, ownerOverride)` is the add of the command and the panel. A refusal
before the vault was used ends with "; the key you gave was not stored".

A paid session treats `keyring.ledger_unconfirmed` as made: its view takes the change over, a cost is said to be booked, a reservation is
named with amount and key, and in both cases the next request is refused with `keyring.ledger_unsaved`.

`leftoverKeyNotices(record, has)`: one sentence per removed entry under whose label a key is still stored (`keys list`).

`KeyRingSession(ledger, KeyRingStore, journal, notices, clock)`: every change goes through the store; `ledger` is only the starting
view. `keyRingStore(path, options)` makes the store of a file; the window gives a wait of 2 seconds. A session that follows a file
(`followFile`, MG-5239: the paid client) takes the same lock itself and does not go through a store.

The lock is the one of MG-5239 (`holdKeyRing`): one name per canonical path, upper and lower case alike. It holds no label.

Wording is in the spec under "Owner texts".
