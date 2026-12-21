# Data model (MG-2204)

## CueRow
| Field | Type | Rule |
|---|---|---|
| position | integer | 1-based album order |
| id, title | string | the album track |
| start_ms | integer | sum of earlier length_ms and gap_ms |
| length_ms | integer | round(latest note end seconds * 1000) |
| gap_ms | integer | 0 for the last row; else the album gap or its own value from the list |

## mg.album.cue_sheet/1 (album.cues.json)
`{"schema", "album": {number, token, hash, tracks}, "gap_rule": "album"|"list", "rows": [{position, id, title, song_revision, start,
start_seconds, length_seconds, gap_seconds}], "total_seconds", "length_rule": "latest note end through the tempo map"}`. `start` is
`H:MM:SS.mmm`.

## Transition report (in the command result and transition-NN-MM.json)
`{"schema": "mg.album.transition/1", "from": {position, id, title, song_revision, window: [from_s, to_s], start_bpm}, "to": {...}, "gap_seconds",
"second_part_starts_at", "notes": {"from", "to"}, "channels": [{track, channel, program, program_resent}], "files": [...]}`.

Validation: tail and head in (0, 600], gap in [0, 600], `--from` in 1..tracks-1, every track has a song version.

Muted tracks and tracks with no note inside their window are not part of the transition preview.
