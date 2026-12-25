# Contract: storing and deleting a ring key

- `KeyVault::stored(label)`: true when anything is stored under the label, false when nothing is, a fault when the store cannot say.
- `askStore(vault, label, secret)` and `storeNewCredential(vault, label, secret)`: never replace a stored value.
- `takeBackCredentials(vault, stored)`: returns "" or the text that names each label it could not take back.
- `addKeyToRing(...)` returns `AddedKey`.
- The order of record and key, and the codes of a failed save or deletion, are in MG-4756's contract (key-ring-update.md).

| Code | When | Exit code of `studio keys` | Record | Stored key |
|---|---|---|---|---|
| `keyring.label_stored` | another value is stored under the label | 7 | unchanged | unchanged |
| `keyring.store_unreadable` | the store cannot say | 3 | unchanged | unchanged |
| `keyring.store_busy` | the store's lock was not free within 5 seconds | 3 | unchanged | unchanged |
| `cred.*` from `put` | the store refused the new key | as today | put back | nothing new |

Wording is in the spec under "Owner texts". No message holds key text.
