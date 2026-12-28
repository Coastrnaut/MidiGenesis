# Contract: storing and deleting a ring key

- `KeyVault::stored(label)`: true when anything is stored under the label, false when nothing is, a fault when the store cannot say.
- `askStore(vault, label, secret)` and `storeNewCredential(vault, label, secret)`: never replace a stored value.
- `storedUnder(vault, label, secret)`: nothing, this key, another (or not readable), can't say.
- `takeBackCredentials(vault, stored)`: returns `stillStoredText`: "" or the text that names each label it could not take back.
- `stillListedText(vault, listed, stored)`: the text when the record could not be put back, by the store's answer per label.
- `KeyVault::holdsMarked(label, mark)`: whether the stored key has the entry's check value; nothing when no key can be read.
- `KeyRingSession::removeKey(label, vault, told, deleteAgreed)`: `told` says whether the stored key was deleted or kept, and why. Without
  `deleteAgreed` it refuses with `keyring.confirm_delete` when the record under the lock says that the person must be asked.
- Record field `key_mark` of an entry: 16 hex characters of salt, `-`, 32 hex characters of SHA-256("mg.key_mark/1:" salt ":" key). Optional.
- `addKeyToRing(...)` returns `AddedKey`.
- `KeyRingChange::tell(putBack)` replaces MG-4756's `notPutBack`: one text, made after the record was put back or not.
- The order of record and key, and the codes of a failed save or deletion, are in MG-4756's contract (key-ring-update.md).

| Code | When | Exit code of `studio keys` | Record | Stored key |
|---|---|---|---|---|
| `keyring.label_stored` | another value is stored under the label | 7 | unchanged | unchanged |
| `keyring.no_free_label` | an import asked about 64 labels and another key is stored under each | 7 | unchanged | unchanged |
| `keyring.store_unreadable` | the store cannot say | 3 | unchanged | unchanged |
| `keyring.store_busy` | the store's lock was not free within 5 seconds, or it could not be made (owner text 3 has a form for each) | 3 | unchanged | unchanged |
| `keyring.duplicate_label` | the label is or was in the ring, in any upper and lower case | 7 | unchanged | unchanged |
| `keyring.confirm_delete` | the record under the lock has an entry without a check value whose key would be deleted, and `--confirm-delete` is missing | 7 | unchanged | unchanged |
| `cred.*` from `put` | the store refused the new key | as today | put back | nothing new |

Wording is in the spec under "Owner texts". No message holds key text.
