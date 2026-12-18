# Contract: `studio keys terms` and the preflight refusal (MG-3528)

## Command
`studio keys terms <key-label> --version TEXT --source TEXT [--ledger PATH] [--json]`

- Success (exit 0): the ledger is saved; JSON `{label, terms: {version, source, recorded_at}}`.
- `keyring.unknown_label` (exit 7): no such live key.
- `keyring.terms_invalid` (exit 7): empty, blank, over 200 characters, control characters, or key-shaped; the value is
  never repeated.
- usage (exit 2): `--version` or `--source` missing.
- `keyring.ledger_write`: the ledger could not be saved.

## Preflight
`keyring.terms_missing`: "key <label> has no provider terms recorded; run `studio keys terms <label> --version ...
--source ...` first; nothing was sent". Nothing reserved, rolled over, recorded or sent.

## keys list
Each key gains `terms` (object) when recorded; absent when none.
