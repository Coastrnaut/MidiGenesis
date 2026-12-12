# Data model: DAW report schema 2 and exact comparator

## Report (schema 2)
Top level as schema 1 (`input`, `reaper_version`, `tempo_timesig_markers`, `project_markers`, `tracks`,
`track_count`, `insert_media_return`, `import_seconds`, `method`) plus `schema_version: 2`.
Per track item with `is_midi` true, `midi` holds the schema 1 summary plus:

| Field | Type | Rule |
|-------|------|------|
| `note_list` | array of Note | every note of the take, sorted by start_ppq, channel, pitch, end_ppq, velocity; duplicates kept |
| `event_list` | array of ControlEvent | every CC-type event of the take, sorted by ppq, kind, channel, number, value |

**Note**: `channel` 0-15, `pitch` 0-127, `velocity` 1-127, `start_ppq`/`end_ppq` take PPQ (integers, informational),
`start_qn`/`end_qn` project QN (6 decimals), `muted` bool.

**ControlEvent**: `kind` one of `cc`, `program`, `pitch_bend`, `channel_pressure`, `poly_aftertouch`; `channel`;
`number` (CC number or poly key; absent otherwise); `value` (bend -8192..8191); `ppq` (informational); `qn`.

## Comparator tuples (internal)
- Note tuple: (channel, pitch, velocity, start tick, end tick, muted, off-grid flag); file side muted=false.
- Event tuple: (kind order cc < program < pitch_bend < channel_pressure < poly_aftertouch, channel, number or -1,
  value, tick, off-grid flag).
- Host QN to tick: `llround(qn * division)`; off grid when `|qn - tick/division| > 1e-6`.

## Comparison record additions (schema 2 runs only)
Per file: `report_schema: 2`; checks `notes_exact`, `controls_exact` with `agree`, `differences`, `state` (`agree` or
`DIFFER`).

## Fixture table (tests/daw/fixtures, division 480, format 1)
Conductor: name "Odd meter"; tempo 500000 us at 0; meter 7/8 at 0; tempo 600000 us (100 BPM) at 1680; marker
"Verse" at 1680; meter 4/4 at 3360; end of track 5280.

Keys (track 1, channel 0, program 0 at 0), notes (start, end, pitch, velocity):
(0,240,60,90) (240,480,64,80) (480,720,67,70) (720,960,62,85) (960,1200,72,100) (1200,1440,65,75)
(1680,2160,60,90) (1680,2160,60,90) (2400,2640,64,95) (3360,3840,67,80) (3840,4320,69,70) (4320,4800,60,60);
CC1 (0,10) (960,64) (2400,100); pitch bend (480,-4096) (1200,4095) (2880,0); end of track 5280.

Bass (track 2, channel 1, program 33 at 0), notes: (0,1680,36,100) (1680,3360,43,90) (3360,4800,40,80)
(4800,5280,36,85); CC7 (0,90); channel pressure (1680,50); poly aftertouch key 40 (3360,30); end of track 5280.

## Planted negatives (count and pitch range unchanged)
| Name | Change in the report | Expected check |
|------|----------------------|----------------|
| interior_pitch | Keys note at 480 pitch 67 → 65 | notes_exact |
| note_end | Keys note at 1200 end 1440 → 1441 ticks | notes_exact |
| velocity | Keys note at 720 velocity 85 → 84 | notes_exact |
| duplicate | second (1680,60) duplicate replaced by a copy of the 2400 note | notes_exact |
| cc_value | Keys CC1 at 960 value 64 → 63 | controls_exact |
| bend_value | Keys bend at 1200 value 4095 → 4000 | controls_exact |
| meter | 7/8 marker written as 4/4 | tempo |
