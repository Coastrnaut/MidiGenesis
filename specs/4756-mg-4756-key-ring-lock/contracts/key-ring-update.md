# Contract: one change to the key-ring record

`Result<KeyRingLedger> updateKeyRingLedger(path, change, options)`; options: `lockWait` (5 s) and `save` (the fault switches of `platform::SaveOptions`, tests only)

Returns the record as saved. Errors, always with the lock released:

| Code | When | Exit code of `studio keys` | Record | Credential |
|---|---|---|---|---|
| `keyring.ledger_busy` (new) | the lock was not free in time, could not be made, or this thread is inside an update | 3 (input/output) | unchanged | untouched |
| `keyring.ledger_read`, `keyring.ledger_corrupt` | the fresh read failed | 3, 4 as today | unchanged | untouched |
| the change's own code (`keyring.duplicate_label`, `keyring.unknown_label`, `keyring.cap_below_spent`, ...) | the change no longer applies | as today | unchanged | untouched |
| `keyring.spend_lowered` (new) | see data-model.md | 7 | unchanged | untouched |
| `keyring.change_invalid` (new) | the result would not be a valid record | 7 | unchanged | untouched |
| the vault's code (`cred.*`) | the credential step failed | as today | unchanged | taken back |
| `keyring.ledger_write` | the save failed | 3 | unchanged | taken back |
| `keyring.ledger_unconfirmed` (new) | the record was replaced, but the disk did not confirm it | 3 | in place | kept |

`Result<KeyRingLedger> addKeyToRing(path, vault, label, secret, cap, ownerOverride)` is the add of the command and the panel. A refusal
before the vault was used ends with "; the key you gave was not stored".

`KeyRingSession(ledger, KeyRingStore, journal, notices, clock)`: every change goes through the store; `ledger` is only the starting
view. `keyRingStore(path)` makes the store of a file.

Lock name: `mgkeyring-` and 32 hexadecimal characters of the hash of the record's canonical path in lower case. It holds no label.

Wording is in the spec under "Owner texts".
