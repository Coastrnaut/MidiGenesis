# Research: Leave muted tracks out of the exported song file

## R1 Where to filter

- Decision: filter when the song file is written, not when the song is built.
- Rationale: stems and clips address a track by its place in the complete song. Filtering earlier would move those places.
- Alternatives: remove the tracks from the composition first. Rejected: `stems.json` must still list them, and the stem numbers would
  move.

## R2 Length of the song file

- Decision: keep the conductor track as built from the complete project.
- Rationale: its end marker is the project's end, and every stem shares it, so song and stems end together even when the longest
  track is muted.

## R3 How a reader finds a kept track

- Decision: with `options.exclude_muted` true, the n-th kept track in `stems.json` (reason not `muted`) is track n of the song file.
- Rationale: no new field, so the format number stays. Exports made by earlier versions with the option still hold every track; a
  reader sees that from `song.tracks`.
- Alternatives: a `song_track` field per stem. Rejected: it would change `stems.json` for default exports too, or appear only
  sometimes.

## R4 Messages about rewritten notes

- Decision: drop messages of tracks that are not in the file and renumber the others to the written file.
