# Contract: `mg_ledger backlog --recordable`

```text
mg_ledger [--root DIR] backlog --recordable [--open-labels LIST] [--json]
```

- Reads `DIR/.autonomy/ledger.json` and `DIR/docs/lab/engineering/backlog/start-labels.tsv` (DIR defaults to the
  repository root as for every `mg_ledger` command). Writes nothing; opens no network connection.
- `--recordable` excludes `--state`, `--write`, `--check` and `--out` (usage error, exit 2).
- `--open-labels LIST`: comma-separated subset of PRE, WIN, X06, T6, AFTER-PAID-WINDOW; default `PRE`; an unknown value
  is a usage error (exit 2).
- There is no option that opens a single id.

## Output (text)

```text
open labels: PRE
recordable:
MG-1201
held:
MG-1202	X06	X06 chain (steer §6)
MG-1203	unlabelled	-
graph open:
MG-1204	MG-1100
```

Sections always appear, possibly empty, in this order; ids sorted by number. `--json` prints one JSON object with the
keys `open_labels`, `recordable`, `held` (objects with `id`, `label`, `reason`), `graph_open` (objects with `id`,
`open_predecessor`), keys in that order, two-space indent, LF line ends.

## Exit codes

| Code | Meaning |
|---|---|
| 0 | lists printed |
| 1 | a label row is refused (`start-labels.tsv:LINE: <unknown label X6 | duplicate id MG-N | id not in ledger MG-N | ...>` on stderr, nothing on stdout) or the ledger cannot be read |
| 2 | usage error |
