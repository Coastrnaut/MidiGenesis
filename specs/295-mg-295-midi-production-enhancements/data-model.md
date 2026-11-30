# Data model: MG-295

## ArticulationMap (`mg.articulation_map` v1)

| Field | Type | Rule |
|---|---|---|
| id | string | 1..64 chars `[A-Za-z0-9_.-]` |
| lead_ticks | int | 1..ppq*4, default max(1, ppq/16) (0 in file = default) |
| length_ticks | int | 1..ppq*4, default = lead |
| velocity | int | 1..127, default 100 |
| articulations | object | keys among normal/staccato/legato/accent/tenuto/marcato; value `{mode:"none"}`, `{mode:"keyswitch",pitch:0..127}`, `{mode:"cc",controller:0..119 not reserved,value:0..127}` |

A map may mix keyswitch and cc entries; unspecified articulations are `none`.
Errors: `artmap.parse`, `artmap.format`, `artmap.version`, `artmap.unknown_articulation`, `artmap.bad_mode`,
`artmap.range`, `artmap.reserved_controller`, `artmap.duplicate_pitch` (two articulations on one keyswitch pitch),
`artmap.unknown_profile`, `artmap.too_large`.

## ControllerLane (`mg.controller_lanes` v1)

| Field | Type | Rule |
|---|---|---|
| track | int (1-based) or string | must resolve to exactly one track |
| target | string | `cc:N` (N 0..119, not reserved), `pitch_bend`, `channel_pressure` |
| interpolation | string | `step` (default) or `linear` |
| resolution_ticks | int | 1..ppq*16, default max(1, ppq/8) |
| replace | bool | default false |
| points | array | >= 1; each `{tick}` or `{bar}` (1-based) plus `value`; strictly increasing ticks |

Errors: `lanes.parse`, `lanes.format`, `lanes.version`, `lanes.too_large`, `lanes.too_many`, `lanes.unknown_track`,
`lanes.ambiguous_track`, `lanes.bad_target`, `lanes.reserved_controller`, `lanes.bad_interpolation`,
`lanes.bad_resolution`, `lanes.no_points`, `lanes.order`, `lanes.range`, `lanes.too_many_events`, and at export
`lanes.conflict` (existing events of the same target in range without replace; or a cc-mode articulation on the same
controller), `lanes.duplicate_target` (two lanes, same track and target, overlapping). Articulation export errors:
`articulation.keyswitch_collision` (a mapped track plays one of the map's keyswitch keys) and
`articulation.controller_conflict` (a mapped track already has events on a controller the map writes).

## Rendering rules

- Step: one event per point. Linear: for consecutive points (t0,v0),(t1,v1): ticks t0, t0+r, ... < t1 with
  value round_half_away(v0 + (v1-v0)*(t-t0)/(t1-t0)); then the final point. Consecutive equal values dropped.
- Keyswitch: chord = notes with equal start; chord articulation = lowest pitch's. Emit at first chord and when the
  chord articulation changes; mapped mode `none` resets nothing (no event) but still counts as the current state.
  Keyswitch interval [max(0, t-lead, lastEnd[pitch]), t) or [0, length) if t == 0; clamped counter when moved.

## ProductionOptions

`articulation` (map), `lanes` (vector), `excludeMuted` (bool), `name` (folder/file stem).

## Production folder

`<name>.mid`, `stems/NN-<safe>.mid`, `stems.json`, `daw_import_checklist.md`.

## stems.json (`mg.stems` v1)

```
{format:"mg.stems", version:1, title, ppq, bars, end_tick, duration_seconds,
 tempos:[{tick, us_per_quarter, bpm, bar (1-based)}], meters:[{tick, numerator, denominator}],
 options:{articulation_map:{id, lead_ticks, length_ticks, velocity, entries}, lanes:[{track, target, interpolation, events, replace}], exclude_muted},
 song:{file, sha256, bytes, tracks},
 stems:[{index, file|null, excluded:null|"empty"|"muted", name, role, channel (1..16), program, gm_name, muted,
         note_count (musical notes, excluding keyswitches), keyswitch_count, keyswitch_clamped, mixed_chords,
         articulation_events (cc mode), pitch_min, pitch_max, first_tick, last_tick, duration_seconds (stem end = song end), sha256, bytes,
         articulation:"applied"|"none"|"skipped_percussion", lanes:[{target, events}]}]}
```

`first_tick`/`last_tick`: first channel-event tick and last note-off/channel-event tick in the stem track
(keyswitches and lanes included). Pitch range over musical notes only (null when none).

## DAW import record (`.autonomy/evidence/MG-295/daw-import-record.json`)

`{feature, daw, version, status: "pending_human_validation"|"passed"|"failed", samples_dir, checked_by, checked_at,
observations[]}` - only the owner changes status.
