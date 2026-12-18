# Contract: generator ids in mg.edit.trace/1 (MG-3692)

## chart-write request

```json
{"...": "existing fields", "generated": [{"strategy": "ID", "notes": [1, 2, 3]}]}
```

Refusals (`chart.write.generator`, nothing written): not a list; an entry that is not `{strategy, notes}`; an id that is
not a registered enabled catalogue strategy (unknown, disabled, a chart-morph policy editor that is not a
catalogue strategy, or one of `write`,
`replace`, `changes`, `policy`, `input_policy`); empty `notes`; a position outside 1..N; a position repeated in or
across entries.

## chart-replace entries

`{"lane", "notes", "generated"?}` and `{"lane", "section", "notes", "generated"?}`; positions count the entry's `notes`
as given. Refusals use `chart.replace.generator`.

## Trace output

- A generator directive: `{"index", "op": ID, "request_index", "lane", "section", "generator": {strategy,
  strategy_version, catalogue_sha256, basis, [declared_notes, traced_notes]}}`.
- Its occurrences: `"generator": "ID@VERSION"`.
- chart-write with every note declared: no `write` directive; removals belong to directive 0 (the first entry).
- chart-replace: the scope trace's `replace` directive appears only when undeclared notes remain; generator directives
  keep their op.
- No generator anywhere: the trace bytes equal the pre-MG-3692 trace.

## Readers

A reader that ignores unknown keys reads the trace as before. MG-3691 reads the generator from the directive op.
