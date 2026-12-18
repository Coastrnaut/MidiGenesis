# Data model: MG-3677

## Sidecar `mg.export.occurrences/1`
| field | meaning |
|---|---|
| schema | "mg.export.occurrences/1" |
| midi_sha256 | sha256 of the exported MIDI bytes |
| chart_sha256 | sha256 of the chart text |
| dialect, timing_rules | as exported |
| id_scheme | {schema "mg.occurrence.id/1", logical "mg.lineage/1"} |
| lineage | null, or {sidecar_sha256, trace_sha256} |
| rows | one per note-on, ordered by (track, note-on index) |
| counts | {notes, inherited, new, untraced} |

## Row
| field | meaning |
|---|---|
| stream | {track, index}: the note's index among the track's note-ons |
| lane | the track name |
| source | {first_line, last_line} of the statement that placed the root event (a derived note has its root's); null when untraced |
| occurrence | MG-3595 expanded occurrence key, null when untraced |
| note_on, note_off | "t<track>.m<message>" ("" when unterminated) |
| midi_id | the `events` id |
| logical_id | "L" + 16 hex |
| origin | "new" or "inherited" |

Validation: every logical_id unique; every midi_id unique within the sidecar (events ids are unique per file).

## Join `mg.occurrences.join/1`
{schema, trace_sha256, before_sha256, after_sha256, occurrences: [{occurrence_id, kind, lane, section, logical_before, logical_after}]} (lane and section from the trace; implement).
