# Data model: Harmony-aware themes

## FollowSpec (ast.h)
| Field | Type | Notes |
|---|---|---|
| kind | Harmony / Track | unchanged |
| target | identifier | unchanged; `main` when omitted |
| mode | optional FollowMode {Snap, Transpose} | new; only with kind Harmony; absent = snap when realized |

JSON: `{"kind":"harmony","target":"main","mode":"transpose"}`; `mode` optional, enum `snap`|`transpose`; a mode
with kind `track` is a schema error (`mgl.schema.enum`/field error).

## Theme loop fit (theme_follow.h)
- `bool themeFitsLoop(Rational theme, Rational loop)`; both > 0.

## Realization
- Input: tiled theme notes of one cell (start, duration, pitch), score chords, timeline, start key, mode.
- Output: same notes, pitches rewritten; nothing persisted.
