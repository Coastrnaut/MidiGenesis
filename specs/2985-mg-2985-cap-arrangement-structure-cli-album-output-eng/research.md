# Research: MG-2985

## R1 Which output carries the track controls
- Decision: `result.track_list[]` of `studio album create --tracks N` (MG-1724; src/cli/studio/studio_album_export.cpp plannedTracks): id, title, key, tempo, slot, energy, built from the committed revision.
- Alternatives: `album check` arc readings (measured from songs; planned tracks have no song yet).

## R2 Which bible field
- Decision: the keys (`--keys`); the tempo band is fixed at its default because `--tracks` cannot go with `--file`.
