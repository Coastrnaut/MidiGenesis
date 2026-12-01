# Contract: workspace library (MG-334)

## Command line

```text
midigenesis_ws library rebuild --index FILE --root DIR [--root DIR]... [--depth N] [--json]
midigenesis_ws library list    --index FILE [--recent N] [--json]
midigenesis_ws library resolve ID --index FILE --root DIR [--root DIR]... [--json]
midigenesis_ws library opened  DIR --index FILE [--json]
midigenesis_ws library forget  ID --index FILE [--json]
```

- rebuild: scans each root (depth 1..8, default 4; symbolic links and junctions not followed; at most 10 000
  directories per root), keeps last-opened times from a readable previous file, reports an unreadable previous file
  and replaces it. Missing roots are reported, others still scanned. Exit 0 (3 when no root exists).
- list: entries sorted by title; `--recent N` lists the N most recently opened. Unreadable file: exit 3 with
  "run library rebuild".
- resolve: kinds found | moved | ambiguous | missing | unknown (identity not in the library); moved updates the file.
  Exit 0 for found/moved, 7 for ambiguous/missing/unknown.
- opened: reads the workspace read-only, records the opening (identity, location, time).
- forget: removes the entry only; the workspace is never touched.

## Library (`midigenesis/workspace/library_index.h`)

See plan.md "Design". Errors: ws.library.missing, ws.library.corrupt, ws.library.schema.
