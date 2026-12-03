# Data model: MG-636

## EngineLimits (derived, not persisted)

| Field | Type | Meaning |
|---|---|---|
| id | string | engine id |
| role | TrackRole | probe role (first role of the engine) |
| minBars | int 1..8, 0 = none | smallest section length from which every probed length up to 8 succeeds |
| minSpan | int 0..fixture span, -1 = none | smallest centred register span from which every probed span up to the fixture span succeeds |
| fixtureSpan | int | register span of the catalogue fixture for the role |
| barsReason | string | error code at minBars-1 (empty when minBars is 1) |
| spanReason | string | error code at minSpan-1 (empty when minSpan is 0) |

## EngineFallback (part of a compile result / compose report)

| Field | Type | Meaning |
|---|---|---|
| requested | string | engine named by the plan / preset |
| used | string | fallback engine that wrote the notes; empty = section left silent |
| code, message | string | the requested engine's error |
| attempts | vector<string> | "engine: [code] message" for each fallback that also failed |

Announced as `mgl.compile.engine_fallback` (warning) with section and track names, or as a compose report note;
`ComposeReport::fallbacks` holds `{track, section, EngineFallback}`.

## Fallback chain (static)

Per TrackRole an ordered list of engine ids (documented on docs/catalog/engine-limits.md). Invariants: every id is
registered, measured minBars == 1, and the requested engine is skipped when it appears in the chain.
