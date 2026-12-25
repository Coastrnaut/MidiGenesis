# Data model: key-ring update

The record `mg.keyring_ledger/1` is unchanged (specs/871-*/data-model.md). New are values in memory only.

| Value | Fields | Rules |
|---|---|---|
| `KeyRingChange` | `apply`, `credential`, `takeBack`, `settles` | `apply` is required. `credential` runs only after `apply` was accepted. `takeBack` runs only when `credential` ran and the record was not saved; it returns what the person must know, or nothing |
| `KeyRingStore` | `update` | runs one `KeyRingChange` and returns the saved record |

## What a change may do to a key

| Field | Allowed |
|---|---|
| label | new keys only at the end; never gone |
| spent | same or higher |
| reserved | same or higher; lower only when `settles` |
| removed | false to true only |
| rollover log | same or longer |
