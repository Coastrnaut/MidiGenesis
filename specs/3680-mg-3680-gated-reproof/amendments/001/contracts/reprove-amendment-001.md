# Contract: `midigenesis factory reprove`, additions from amendment 001

```
midigenesis factory reprove --plan FILE --out DIR [--json]
```

The command line, the exit codes (0, 5, 2 and 3) and the stdout lines are unchanged from the parent contract.

New plan item kinds:

- `reexport`: `{id, kind: "reexport", dialect, chart, midi, credit[, purpose][, made_build][, census][, historical]}`.
- `record`: `{id, kind: "record", reason[, purpose][, census][, historical]}`.

Any item may carry `census`, a list of labels drawn from {invalid, pending, revoked, copy, broad, mismatch, historical,
cited}.

New codes:

- `reprove.reexport_differs`: the bytes differ, or nothing was built from the chart.
- `reprove.not_reprovable`: a record item, carrying its reason.

The plan is refused with `factory.usage`, with nothing written, in any of these cases:

- an unknown label;
- a repeated label;
- `census` is not a list of strings;
- `historical` is not an object of strings or nulls;
- a `reexport` item is missing `dialect`, `chart`, `midi` or `credit`;
- a `reexport` id is not a safe file name (`[A-Za-z0-9._-]{1,128}`, not `.` or `..`);
- a `record` item has no `reason`.

New outputs in DIR:

- `reexport/<id>.mid` for each re-export whose chart built;
- `census.tsv`, which has one row per result;
- in `reprove.json`: `census`, `census_file`, the totals `reexports`, `reexports_differ` and `records`, and the new
  result fields described in data-model.md.

Nothing is written outside DIR. Archived inputs are only read.
