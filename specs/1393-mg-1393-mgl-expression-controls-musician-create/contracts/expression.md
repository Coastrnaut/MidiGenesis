# Contract: pressure and MPE (MG-1393)

## Plan

| Form | Channel pressure | Poly pressure |
|---|---|---|
| Text, in a PATCH block | `PRESSURE 80 AT BAR 2 [BEAT b]` | `PRESSURE E4 60 AT BAR 2 [BEAT b]` |
| JSON operation | `{"op":"pressure","value":80,"at":{"bar":2}}` | the same with `"pitch":"E4"` |

- Value 0..127, key in the MIDI range; otherwise `mgl.sem.range`. The place must lie in the patch region
  (`mgl.patch.outside_region`). A missing value or place is `mgl.patch.argument`.
- A second event for the same channel, or the same key, at the same tick replaces the first.
- `CLEAR CONTROLS` removes pressure with the other controllers.

## MPE

A zone track on channel 1 (or 16) states `CC 101 = 0`, `CC 100 = 6`, `CC 6 = n` at the start, n = 1..15 voices. Voice
tracks use the next n channels (2 up, or 15 down) with NOTE, BEND, `CC 74` and PRESSURE. Two zones may not overlap; the
later announcement wins, as in the MIDI specification.

## Report

`midigenesis analyze FILE` adds, only when the song has pressure events or a zone:

```json
"expression": {"channelPressure": 4, "polyPressure": 0,
  "mpeZones": [{"channel": 1, "voices": 2, "notes": 2, "bends": 2, "timbre": 1, "pressure": 4}]}
```

Channels are written 1..16. The counts of a zone are those on its voice channels.
