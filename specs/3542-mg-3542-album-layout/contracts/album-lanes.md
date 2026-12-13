# Contract: album export

```text
midigenesis lanes album SONG [SONG ...] --layout LAYOUT --dir DIR [--assign "PART=LANE,..."] [--keep-sounds] [--exclude-muted] [--report FILE.json] [--verbose]
```

Takes 1 to 999 songs. A part name on different lanes gets one line, also in the report field `different_lanes`:
`"Glow": lane 17 in song 01, own track in song 03`. `--assign` takes part names only and holds for every song that has the part;
a name that no song has is refused (`lanes.assign`). A name may hold a comma: an entry ends at the comma after its number.

Writes `DIR/01 <title>.mid`, `DIR/02 <title>.mid`, ... with every lane. `DIR` is made when its parent exists. Any problem with any song, a path or an existing
file: nothing is written, and a folder made for the album is removed. Exit codes: 2 usage, 3 file, 4 not readable, 5 refused layout or song; the refusal names
the song. The report has the schema `mg.lane_album` version 1: the layout, and per song the file, its SHA-256 and the report of the single export.

Album document: optional field `lane_layout`, a full `mg.daw_layout` document; an invalid one is refused with `ws.album.lane_layout`. It counts towards the
album's limit of 12 KiB (the shipped layout with 26 lanes takes about 3 KiB).

```text
midigenesis_ws studio album lanes [--set LAYOUT | --clear]
midigenesis_ws studio album export-lanes --out DIR [--assign "PART=LANE,..."] [--keep-sounds] [--exclude-muted] [--album-revision TOKEN]
```

`album lanes` shows, stores or removes the layout as a new album revision. `album export-lanes` writes the same files as above and
`album.lanes.manifest.json`; `ws.album.lane_layout` when no layout is stored, `ws.album.export_lanes` when a song cannot be exported. All files or none.
