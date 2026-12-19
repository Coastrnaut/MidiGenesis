# Contract: `studio album create` planned tracks (MG-1724)

Parameters (new): `tracks` (string, digits, 1..16), `track_titles` (string, comma-separated titles). Both go with
`title` + `keys`; with only `track_titles` the count is the number of titles (same 1..16 bound); repeated titles
are allowed (track ids stay unique); with `file` the command fails `studio.usage.album` (exit 2).

Output (added only when either is given): `track_list`: array of `{id, title, key, tempo, energy, slot}` in album
order. Existing fields unchanged; `album.tracks` is the stored count.

Errors (exit 2, nothing stored): `studio.usage.album` for a count outside 1..16 or not a whole number, a count that
differs from the number of titles, an empty or over-long title, or the options with `--file`.
