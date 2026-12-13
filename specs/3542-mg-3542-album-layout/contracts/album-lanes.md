# Contract: album export

```text
midigenesis lanes album SONG [SONG ...] --layout LAYOUT --dir DIR [--keep-sounds] [--exclude-muted] [--report FILE.json]
```

Writes `DIR/01 <title>.mid`, `DIR/02 <title>.mid`, ... with every lane. Any problem with any song or an existing file: nothing is written.

Album document: optional field `lane_layout`. `midigenesis studio album lanes --set LAYOUT` stores it, `--clear` removes it; `midigenesis studio album
export-lanes --out DIR` exports every song of the album with it (`ws.album.lane_layout` when none is stored).
