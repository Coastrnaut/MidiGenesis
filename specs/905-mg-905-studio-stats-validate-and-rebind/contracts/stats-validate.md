# Contract: `studio stats validate`

```text
midigenesis_studio_core studio stats validate [--reference-dir DIR] [--record FILE] [--simulate [--record-out FILE]] [--out FILE] [--json]
midigenesis_ws studio stats validate ...   (same catalog entry)
```

- Side effect read without --out/--record-out (catalog side effect "write": it may write those two files only); no
  song; exit codes 0 (also when an id fails: the document says so), 1 (internal), 2 (`studio.usage.params`,
  `studio.usage.params`, `studio.usage.data` for an unreadable directory or unwritable output).
- Assembly: per id in VALIDATED_METHODS order `check_reference` with the C++ function; record from `--simulate` or the
  file; document as `validated_methods` plus bindings and deviations.
- Examples: `studio stats validate --json` exit 0 with 20 validated; `studio stats validate --record-out x.json` exit 2
  (needs --simulate).
