# Contract: `studio smf dump|diff|write` (MG-917)

Studio family `mg.studio.cli/1`; both hosts (midigenesis_ws, midigenesis_studio_core). Songless: `--input` is the
command's own file. Side effect `read` (write only writes `--out`). Base revision `none`. Output is the envelope
`result`; keys sorted; file names and sha256 only.

## smf dump

`studio smf dump --input F.mid [--notes] [--maps] --json`

| key | value |
|---|---|
| schema | `mg.smf.dump/1` |
| input | {name, sha256} |
| format, ppq | integers |
| tracks | [{name, events}] |
| notes | only with --notes: [[track, onset, pitch, duration, velocity, channel]] |
| tempo_map, metre_map | only with --maps: [[tick, usec]], [[tick, num, den]] |

Events: `[tick, "on", ch, pitch, vel]`, `[tick, "off", ch, pitch]`, `[tick, "tempo", usec]`,
`[tick, "metre", num, den]`, `[tick, "meta", type, "hex"]`, `[tick, "ctl", status, "hex"]` (SysEx: status F0/F7 and
payload; other channel events: status and data bytes).

## smf diff

`studio smf diff --a F --b G [--what events|notes|maps] [--drop-report R] --json`

Always: schema `mg.smf.diff/1`, what, inputs {a, b}, identical, outcome (`identical` | `different`).
- events: first_difference (null or {track, track_name, event_index, tick, a, b}); header difference: track null,
  track_name "header", event_index null, tick 0, a/b [format, ppq].
- notes: notes_a, notes_b, exact, lost, added, diffs [{kind: notes|tempo|metre, track (name or null), count}],
  f1 {tp, fp, fn, precision, recall, f1, unmatched}, tempo_identical, metre_identical, reported, unreported,
  drop_items. identical = lost + added == 0.
- maps: tempo_identical, metre_identical, tempo_map_a, metre_map_a, tempo_map_b, metre_map_b; identical = both flags.

## smf write

`studio smf write --from J --out F.mid [--layout events|voices|control] [--like SONG] [--overwrite] [--dry-run] --json`

| layout | --from | bytes as |
|---|---|---|
| events | a dump result ({format, ppq, tracks}) | smf.write |
| events + --like SONG | {notes: [...]} or a bare notes array | smf.write(e64 rebuild(read(SONG), notes)) |
| voices | {voices: [{name, notes: [{tick, dur, pitch}]}]} | validity.smf_bytes |
| control | {tempo_usec, metre: [num, den], notes: [[onset, pitch, duration, velocity]]} | e59 write_smf |

Result: schema `mg.smf.write/1`, layout, from {name, sha256}, like ({name, sha256} or null), out (file name), sha256,
bytes, written, tracks, notes.

## Exit codes and errors

| exit | codes |
|---|---|
| 0 | ok (diff reports its verdict in outcome) |
| 2 | studio.usage.* (missing option, unknown --what/--layout, --like with a non-events layout, --drop-report without --what notes, schema violation) |
| 3 | studio.io.input / a / b / from / like / drop_report / output |
| 4 | studio.parse.from / drop_report (not JSON) |
| 5 | studio.validation.midi.* (reader refusals), studio.validation.smf.doc.* (event_range, ticks_decrease, notes, shape, voices, control, metre, tempo, hex, track_name) |
| 7 | studio.output.exists |

## Keys the migrations read (condition 9 key-presence list)

dump: format, ppq, tracks[].name, tracks[].events, notes, tempo_map, metre_map. diff notes: notes_a, notes_b, exact,
lost, added, diffs, f1.tp/fp/fn/precision/recall/f1/unmatched, tempo_identical, metre_identical, reported, unreported,
drop_items. diff events: first_difference. write: sha256, out, tracks, notes.
