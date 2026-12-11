# Data model: mg_order reads start labels (MG-1143)

## StartLabelRow (one line of start-labels.tsv)

| Field | Type | Rule |
|---|---|---|
| id | `MG-NNN` or `MG-NNNN` (optional letter suffix as in the ledger) | must exist in the ledger; at most one row per id |
| label | enum | exactly one of PRE, WIN, X06, T6, AFTER-PAID-WINDOW |
| reason | text | not empty; no tab or line end |

File rules: UTF-8, first line exactly `id\tlabel\treason`, LF or CRLF line ends accepted, blank lines ignored, rows in any
order (output is sorted). Errors: `unknown label`, `duplicate id`, `id not in ledger`, `bad header`, `missing field`,
each naming the 1-based line number.

## OpenLabelSet

Set of labels open for the run, from `--open-labels` (comma-separated), default `{PRE}`. Printed in the header in
vocabulary order.

## Classification of each open ledger id (state != pass)

```text
graph open            -> not offered; listed under "graph open" with its first open predecessor (story 1, case 4)
graph closed, label open        -> recordable
graph closed, label not open    -> held (label, reason)
graph closed, no row            -> held (label "unlabelled", reason "-")
```

Passed ids are not listed. Sort key: numeric id, then suffix.

## Output sections (text form)

1. `open labels: PRE[,X06...]`
2. `recordable:` then one id per line
3. `held:` then `MG-NNNN\tlabel\treason`
4. `graph open:` then `MG-NNNN\topen predecessor`

The JSON form carries the same four sections as keys `open_labels`, `recordable`, `held`, `graph_open`.
