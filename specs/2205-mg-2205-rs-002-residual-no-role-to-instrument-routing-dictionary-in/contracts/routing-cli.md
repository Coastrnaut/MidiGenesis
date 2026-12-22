# Contract: `midigenesis export FILE --out OUT.mid --routing R.json` (MG-2205)

- R.json missing: written from the song (data-model.md), then used; prints `routing: wrote R.json routes=<n>`.
- R.json present: read, checked, used; prints `routing: read R.json routes=<n>`.
- For each track whose channel or program changes: `routing_change: track <i> role <role> channel <a>-><b> program <p>-><q>`
  (1-based numbers), then the planned export report as today.
- Refusals (exit 5, nothing written, R.json untouched):
  `export.routing.invalid` (schema, number range, duplicate or unknown role, size, unknown key),
  `export.routing.missing_role` (a song role absent from the file),
  `export.routing.moved` (the channel plan would move a lane off its dictionary channel).
- Without `--routing`: unchanged behaviour and bytes. `--routing` without `--out` is refused (exit 2).
