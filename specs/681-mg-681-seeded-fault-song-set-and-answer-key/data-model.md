# Data model: Seeded-fault song set (MG-681)

## FaultRequest

| Field | Type | Rule |
|---|---|---|
| songId | string | recorded in the label, e.g. `main-01` |
| faultClass | string | one of the five frozen names, else `fault.unknown_class` |
| seed | uint64 | frozen by rule D4 |

## Fault label (`midigenesis.r6.fault_labels.v1`)

See [contracts/fault-labels.md](contracts/fault-labels.md). Fields: schema, generator_version, song, class, seed,
track (string or null), track_id (-1 for song-level), section, bar, bar_last (1-based), start_tick, end_tick, params,
changes {removed_notes, moved_notes, added_notes, tempo_set, section_changes}, input_sha256, output_sha256; for the
recurrence class the test tool adds `recurrence {before, after, ceiling, measure}`.

## Refusal entry

`{status: "refused", song, class, seed, error {code, message}}`; codes: `fault.unknown_class`, `fault.no_chord_tone`,
`fault.no_collision`, `fault.no_section`, `fault.no_steady_section`, `fault.no_melody_bar`.

## Answer key (`midigenesis.r6.fault_set.v1`, tests/r6/faults/answer-key.json)

schema, generator_version, compile_seed (20261203), song_dir, seed_rule, classes (frozen order), entries (song order,
then class order; label or refusal).

## Manifest (`midigenesis.r6.fault_manifest.v1`, tests/r6/faults/manifest.json)

schema, files {`answer-key.json`, `README.md`: sha256 of the LF text}, songs [{song, class, composition_sha256,
smf_sha256}] for every planted fault.

## State

Pure functions; nothing is persisted by the library. `--write` rewrites the two JSON files; without it the check is
read-only.
