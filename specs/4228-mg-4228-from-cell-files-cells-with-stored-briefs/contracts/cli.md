# Contract: `factory record from-cell` with stored briefs (MG-4228)

```text
midigenesis factory record from-cell --run RUN --cell N --song DIR [--pool POOL.json] [--sent-briefs FILE] [--gate-ref TEXT]
```

`--sent-briefs FILE`: the list of stored briefs of the plan. Default: `sent-briefs.json` beside the run folder. It is read only when the plan
names stored briefs. The brief files are found relative to the list, as in the plan.

| Case | Code | The message names |
|---|---|---|
| the list cannot be read | `factory.from_cell_brief` | the cell, the path that was tried, `--sent-briefs` |
| the list has another hash than the plan's | `factory.from_cell_brief` | the cell, the list's hash, the plan's hash |
| the list has no entry for the cell | `factory.from_cell_brief` | the cell, and that the run folder and the list must be the ones that were planned |
| the pool file has another hash than the plan's | `factory.from_cell_pool` | the cell, the file, its hash, the plan's hash, `--pool` |
| the brief's text has another hash than its entry | `factory.from_cell_brief` | the cell, the text's hash, the entry's hash |
| the list or the entry is malformed, or the brief file cannot be read | `factory.from_cell_brief` | the cell, what is wrong |
| the request that is built from the brief is not the plan's | `factory.from_cell_prompt` | the part that differs, as before |
| `--sent-briefs` for a plan without stored briefs | `factory.from_cell_brief` | that the plan has none |

The pool file is compared only for a plan with stored briefs; for other plans the request itself proves the brief, as before.

Every case exits 5 and writes nothing. The output of a filed cell does not change.
