# Research: One album, from the automatic run to the exported files

## R1 Finding every pair

- Decision: the six expected pairs are written as text (`t1:t2` and so on). Each listed pair is brought into name order and must be one of them; a double, an
  unknown and a missing pair each fail with their names.
- Alternatives: counting only (one pair twice and one missing would pass).

## R2 Same song versions

- Decision: compare `tracks[i].song_revision` of the duplicate check with `album.track_sources[i].song_revision` of the export, and both album tokens with
  the token of the automatic run.

## R3 Files on disk

- Decision: the script lists the export folder itself. Expected are 4 `.mid`, 4 `.mgl`, `manifest.json` and `album.export.manifest.json`, and every name of the
  command's file list.

## R4 Refused second export

- Decision: take a checksum of every file, export again without `--overwrite`, expect exit code 7 with `studio.output.exists` and compare the checksums.
- A folder that holds one planted file with the name of an export file: refused the same way, and the planted file stays the only one.
