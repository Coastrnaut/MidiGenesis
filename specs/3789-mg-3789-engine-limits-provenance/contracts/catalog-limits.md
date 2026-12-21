# Contract: limits in the catalogue

## `midigenesis catalog ID`

All lines of before keep their text and order. Directly after `min_register_span=` come two lines, one for each situation:

```text
limits.catalogue=min_section_bars:5 min_register_span:12 measured_on:"D minor, 128 BPM, 4/4, chords i VI III VII, from bar 1, role lead, register 60..91, seed 2026, engine version 1"
limits.song=min_section_bars:5 min_register_span:14 measured_on:"C major, 100 BPM, 4/4, chords I V vi IV, from bar 9, role lead, register 60..91, seed 2026, engine version 1"
```

A limit that does not exist reads `none`. The values of `limits.catalogue` equal the two lines before it.

## The page `engine-limits.md`

- The input list names both situations.
- Each engine's row has the limits of both situations, the engine version, the reasons of both, and `differs` when the limits are not the same.
- The summary counts the engines whose limits differ.
- `catalog_tool limits-check` fails when a fresh measurement gives another page.

## Replacement of an engine

Unchanged: warning `mgl.compile.engine_fallback`, one per section and track, text of `describeFallback`.
