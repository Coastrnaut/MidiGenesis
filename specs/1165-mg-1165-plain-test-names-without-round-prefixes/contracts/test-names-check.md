# Contract: `mg_ledger test-names`

```text
mg_ledger test-names --build-dir DIR [--map FILE]
```

- Fails on: a registered name or label with a round token; duplicate old row; non-retired new name not registered;
  two rows with the same new name. Each finding names the item.
- Exit 0 / 1 / 2 (bad option, unreadable map or build tree).
- CTests: `governance.test_names_plain` (configured Release tree) and `governance.test_names_plain_negative` (planted
  map and name list: round-token name, round-token label, duplicate row, unregistered new name, and `background_check`
  which passes).
