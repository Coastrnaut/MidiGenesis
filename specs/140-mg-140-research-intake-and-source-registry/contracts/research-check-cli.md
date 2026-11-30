# Contract: scripts/research_check.py

```
python -I scripts/research_check.py [--file PATH]
```

- Default PATH: `<repo>/docs/research/sources.json`.
- `--register MD` (T014, FR-006): drift-check a Markdown register — every JSON source id appears as `**S###**`, no unknown `S###`, every MG-137..MG-301 has a `| MG-NNN |` feature-map row. When `--file` is omitted, `docs/research/source-register.md` is checked by default.
- Exit 0: register valid; stdout ends with `OK: <N> sources, 165/165 features covered (<S> by source, <R> by rationale)` and per-category counts.
- Exit 1: one or more violations; each printed on its own line prefixed `ERROR`, naming the entry id (or feature id) and field, e.g. `ERROR S007.limitations: empty`.
- Exit 2: file missing or invalid JSON (`ERROR cannot read ...`).
- Never accesses the network; never writes files.
