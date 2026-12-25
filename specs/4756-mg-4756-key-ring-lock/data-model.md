# Data model: key-ring update

The record `mg.keyring_ledger/1` is unchanged (specs/871-*/data-model.md). New are values in memory only.

| Value | Fields | Rules |
|---|---|---|
| `KeyRingChange` | `apply`, `credential`, `takeBack`, `notPutBack`, `settles` | `apply` is required. `credential` runs only after the changed record was saved. `takeBack` runs only when `credential` failed, `notPutBack` only when the record could not be put back; both return what the person must know |
| `KeyRingStore` | `update` | runs one `KeyRingChange` and returns the saved record |

## What a change may do to a key

| Field | Allowed |
|---|---|
| label | new keys only at the end; never gone |
| spent | same or higher |
| reserved | same or higher; lower only when `settles` |
| removed | false to true only |
| rollover log | same or longer |

The guard is a second line of defence for these fields only. It cannot see a cap that comes back, lost terms or a cleared "exhausted"
mark; these are safe because every writer changes the fresh copy.
