# Contract: occurrence sidecar, lineage and join

```text
midigenesis midi-export CHART --dialect funk|industrial --out FILE.mid [--credit TEXT]
    [--occurrences SIDECAR.json [--lineage-sidecar PREV.json --lineage-trace TRACE.json]]
midigenesis occurrences join --trace TRACE.json --before PREV.json --after NEW.json [--out FILE.json]
```

Exit codes: 0 written; 2 usage; 3 input or output; 4 chart error (as midi-export); 5 lineage or join refusal.
Refusal codes: `occurrences.usage`, `occurrences.lineage_missing` (a trace id is absent from a sidecar),
`occurrences.lineage_duplicate` (a logical id would be given twice), `occurrences.trace` (not an edit trace),
`occurrences.schema` (not a sidecar).
With a lineage, the MIDI and the sidecar are both
written only after the lineage succeeds.
Trace inputs: a bare mg.edit.trace/1, a result with `edit_trace`, or a result with `scopes[].edit_trace`.
Trace amendment: every mg.edit.trace/1 carries `matcher` (open object, at least schema and mode) and `id_scheme`.
