# Contract: `--engine-family` on the studio CLI (MG-897)

Family rules: docs/lab/engineering/rounds/round6/contracts/engine-families.md (frozen before any E44 run).

## Commands

- `studio validity matrix --input <song.mgl> [--seed N] --engine-family <name>` (midigenesis_ws)
- `studio reproduce --mgl <song.mgl> [--seed N] [--engine-mode ...] --engine-family <name>` (midigenesis_studio_core)

`<name>`: `declared | primary | alternate | contrast`.

## Result

Without the option: unchanged bytes, no `engine_family` key. With it, `result.engine_family`:

```json
{"name": "contrast", "engine_cells": 1, "substituted": 1, "kept_declared": 0, "fallback": 0, "authored_cells": 2}
```

## Errors

| case | exit | code |
|---|---|---|
| unknown name | 2 | `studio.usage.engine_family` |
| matrix with `--project`, or `--input` not an MGL plan | 2 | `studio.usage.engine_family` |

A substitute failing in a section: warning `mgl.compile.engine_fallback` (MG-636), counted as fallback.
