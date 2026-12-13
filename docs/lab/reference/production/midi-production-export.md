# Production MIDI export (MG-295)

`midigenesis midi-export` (and File > Export production MIDI... in the studio) writes a folder that is ready to
drag into a DAW. It works offline and never changes the project: articulation maps and controller lanes are
applied only to the exported copy.

```
midigenesis midi-export FILE.mid|FILE.mgproj --dir DIR [--name NAME]
        [--articulations none|keyswitch-basic|cc-basic|MAP.json] [--lanes LANES.json] [--exclude-muted] [--no-program-changes] [--song-marks]
```

Output: `DIR/NAME/` with `NAME.mid`, `stems/NN-<track>.mid`, `stems.json`, `daw_import_checklist.md`. An existing
`DIR/NAME` is refused (exit 3), never overwritten; a failed export leaves nothing behind. Exit codes: 2 usage,
3 I/O, 4 input not readable, 5 invalid map/lanes/composition. With default options the song file is byte-identical
to the regular MIDI export (`generate --out`), and repeated exports are byte-identical.

## Articulation maps

Notes carry an articulation (normal, staccato, legato, accent, tenuto, marcato). A map turns it into keyswitch notes
or controller values:

| Profile | Writes |
|---|---|
| `none` (default) | nothing |
| `keyswitch-basic` | keys 24..29 (normal..marcato; 24 = C1 with middle C = C4, shown as C0 in Ableton Live), velocity 100, starting ppq/16 ticks before the note and ending at the note |
| `cc-basic` | controller 20 (undefined in the MIDI 1.0 controller table) with values 0, 20, 40, 60, 80, 100 at the note start |

Events are written before the first note of a track and then only when the articulation changes. Notes that start
together form a chord whose lowest note decides. A keyswitch never starts before tick 0 or before the previous
keyswitch on the same key ends (such keyswitches are counted as clamped). Percussion-channel tracks are never mapped.
A track that plays one of the map's keyswitch keys is refused (`articulation.keyswitch_collision`).

`midi-export --preview` lists these events before anything is written: each keyswitch with its key, bar and ticks, each
controller event with its value, and how many controller, pitch bend and pressure events each track will hold. It takes the
same options and refuses the same songs as the export; `--dir` is not needed.

User map (`mg.articulation_map` v1):

```json
{"format": "mg.articulation_map", "version": 1, "id": "my-strings", "lead_ticks": 20, "length_ticks": 10, "velocity": 64,
 "articulations": {"normal": {"mode": "keyswitch", "pitch": 0}, "staccato": {"mode": "keyswitch", "pitch": 1},
                   "accent": {"mode": "cc", "controller": 21, "value": 90}, "tenuto": {"mode": "none"}}}
```

## Controller lanes

`mg.controller_lanes` v1 (see `tests/fixtures/production/lanes_expression.json`):

```json
{"format": "mg.controller_lanes", "version": 1, "lanes": [
  {"track": 1, "target": "cc:11", "interpolation": "linear", "resolution_ticks": 60,
   "points": [{"bar": 1, "value": 0}, {"bar": 2, "value": 127}]},
  {"track": "Bass", "target": "pitch_bend", "points": [{"tick": 0, "value": 0}, {"tick": 960, "value": 4096}]}]}
```

- `track`: 1-based position or an exact, unique track name. `target`: `cc:N`, `pitch_bend` (-8192..8191) or
  `channel_pressure` (0..127). Controllers 0, 32, 6, 38, 96..101 and 120..127 are refused (bank select, data entry,
  RPN/NRPN, channel mode).
- `interpolation`: `step` (one event per point) or `linear` (one value per `resolution_ticks`, default ppq/8, rounded
  half away from zero, ending exactly on the last point); repeated values are dropped.
- Points are strictly increasing and inside the song. A lane overlapping existing events of the same target on that
  track is refused unless `"replace": true`. Limits: 1 MiB file, 64 lanes, 200,000 events.

## stems.json

With `--no-program-changes` no file holds a program change or a bank select (controllers 0 and 32). `options.program_changes` is then `false`, and the
checklist says that the sounds are chosen in the DAW; without the option that field is not written.

With `--exclude-muted`, muted tracks are left out of the song file, the stems and the clips. `stems.json` still lists them, with
`excluded: muted` (also when the track is empty). A kept track then stands in the song file after the kept tracks before it, and
`song.tracks` is the number of tracks in the file. When only muted tracks hold music the export is refused
(`production.empty`). Without the option every track is in the song file. Solo has no effect on the export.

Song: title, ppq, bars, end tick, duration, tempo and meter changes, options used (full articulation map; per lane
track, target, interpolation, event count and `replace`), song file fingerprint. Per track:
file (or `excluded`: `empty` / `muted`), name, role, `muted` flag, channel (1..16), program and General MIDI name, note count
(keyswitches excluded), keyswitch count and clamps, mixed chords, articulation controller events, pitch range, first
and last event tick, duration, SHA-256 and size, lanes applied.

A clip (a section written as its own file) starts with the program, the held pedal, the pitch bend and the channel pressure
that the song has at that moment. `clips[].start_state` lists a bend or pressure that was carried over; other controllers in
force are listed in `controller_state` and not written.

## Verification

- `oracle.production_midi` / `oracle.production_midi_fixture`: an independent standard-C++ SMF reader
  (`tests/oracles/fileformat/smf.cpp`, MG-861) re-derives every metadata value, keyswitch and lane event.
- Real DAW import: human-only, see [daw-import-checklist.md](daw-import-checklist.md).
