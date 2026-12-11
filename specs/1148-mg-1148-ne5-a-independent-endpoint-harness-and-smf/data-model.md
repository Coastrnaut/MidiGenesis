# Data Model: MG-1148 NE5' a

## Endpoint identity

| Field | Type | Rule |
|---|---|---|
| binary_sha256 | hex string (64) | sha256 of the running endpoint binary (read via `argv[0]`) |
| sources_sha256 | hex string (64) | sha256 of the bytes of `mg_oracle_ne5.sources` |
| endpoint_hash | hex string (64) | sha256 of `"ne5-endpoint-v1\n" + binary_sha256 + "\n" + sources_sha256 + "\n"` |

Source manifest `mg_oracle_ne5.sources`: one line per source, `<sha256>  <path relative to source root>`, sorted by
path, LF line ends. A missing manifest or binary stops the run with exit 3 (io), never an empty hash.

## Song input (`ne5-song-v1`)

| Field | Type | Rule |
|---|---|---|
| schema | string | must equal `ne5-song-v1`, else `missing_record` |
| song_id | string | `[A-Za-z0-9_-]`, 1-64 characters (output file stem); otherwise refused, exit 7 |
| smf | string | path relative to the song file |
| division | int | must equal the SMF header division, else `division_mismatch` |
| windows | array of {id: string, start_tick: int, end_tick: int} | absent, empty or malformed: `missing_record`; each window needs 0 <= start_tick < end_tick |
| role_map | object track name -> role | absent or malformed: `missing_record`; roles are non-empty strings |

Relations: window ranges are half-open [start_tick, end_tick) in the SMF division; a window is covered when at least
one paired note's on tick lies in its range.

## Canonical event

(role, channel, track, on, off, pitch, velocity): role from the role map (string), channel 0-15, track = the track's
first FF 03 name, on and off in raw source ticks (off > on, or off = on for a zero-length note), pitch 0-127, velocity
1-127 (the note-on velocity). Pairing per track and per (channel, key), first in first out; velocity-0 note-on is a
note-off.

Unpaired notes: a note that the reporting pairing closes at the end of the track (`closedAtEnd`) is NOT a canonical
event; it is reported once, as `unclosed_note`, from the pairing flag. An unmatched note-off creates no event and is
reported once as `unmatched_off`. Notes on a track missing from the role map ARE canonical events with role
`unmapped` (they appear in the TSV) and the song fails with `unmapped_role` once per such track.

## Multiset

Map canonical event -> count (>= 1), serialized in ascending tuple order (role, track byte-wise; others numeric).

## Failure

| Code | Fields | Raised when |
|---|---|---|
| smf_refused | reason, offset, track, status | the oracle reader refuses the file (includes SMPTE division) |
| missing_record | field | schema, windows or role_map absent or malformed |
| division_mismatch | song_division, smf_division | division differs |
| missing_window | window id | no paired note's on tick in [start, end) |
| empty_track | track, role | a role-mapped track name has no note events (or no such track exists) |
| unmapped_role | track | a track with notes is not in the role map |
| track_id_ambiguous | tracks | two note tracks share a name, or a note track has no name |
| unclosed_note | track, tick, channel, key | note-on with no note-off before end of track |
| unmatched_off | track, tick, channel, key | note-off with no open note |

Tracks with no note events that are not in the role map are ignored and listed under `ignored_tracks`.

## Verdict states

`pass` (zero failures, exit 0) or `fail` (one or more failures, exit 5). Path and overwrite refusals and a bad
`song_id` exit 7, usage errors exit 2 and an unreadable identity or input exits 3; all of them write nothing (MG-1023
table).
