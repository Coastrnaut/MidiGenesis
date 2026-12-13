# Quickstart: one album, from the automatic run to the exported files

1. `midigenesis_ws studio auto album --project P --album-brief B.json --provider offline --json` stores album revision 1.
2. `midigenesis_ws studio album duplicates --project P --json` lists six pairs for four tracks and names each song version.
3. `midigenesis_ws studio album export --project P --out DIR --json` writes one MIDI file and one plan per track; `album.track_sources` names the same versions.

Test: `cli.auto_album_saves_album` (extended; written, not run in this build phase).
