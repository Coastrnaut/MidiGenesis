# Contract: catalogue verification matrix (schema_version 1)

```
{ "schema": "midigenesis.catalog-verification-matrix", "schema_version": 1,
  "scope": "Catalogue behaviour only: no music quality judgement and no music selection authority.",
  "denominator": N, "edge_contexts": [11 names], "exceptions_file": "tests/catalog/verification-exceptions.json",
  "entries": [ { "id", "class", "enabled", "status", "checks": { "fixture", "replay", "state_isolation",
                 "serial_vs_concurrent", "edges": { "<context>": "<verdict>" } }, "tests": [..], "gaps": [..] } ] }
```

Canonical JSON (sorted keys, one-space indent), LF. Written only by `catalog_verify_tool matrix ROOT --write`.
Pass line: `matrix: N ids, ... 0 failures, matrix fresh`; status counts line: `matrix status: verified A, verified with gaps B, not executed C`.
