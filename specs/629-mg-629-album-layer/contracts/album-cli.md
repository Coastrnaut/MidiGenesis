# Contract: `midigenesis_ws album`

All subcommands accept `--json` (one JSON object on stdout). Exit codes as the workspace CLI (0 ok, 2 usage, 3 I/O,
4 parse, 5 validation, 6 export, 7 refused).

| command | effect |
|---|---|
| `album show DIR` | current album, token, readings (read-only, no lock) |
| `album set DIR --file ALBUM.json [--base TOKEN] [--reason TEXT]` | commits the album document (person) |
| `album add-track DIR --mgl FILE --id ID [--title T] [--slot S] [--seed N] [--base TOKEN]` | compiles the plan, stores it as the head of a new alternative branch `album-<id>`; attaches it to the planned track with that id (keeping its slot) or appends a new track; key, tempo and energy are taken from the plan |
| `album sequence DIR [--apply --base TOKEN]` | without `--apply`: preview only, nothing is written (`"applied": false`; text output says "preview only; nothing was changed"); with `--apply` (requires `--base`, else usage exit 2): commits the arc-template order as a new album revision with arc slots by position, stale check against the base (`"applied": true` plus the revision) |
| `album check DIR` | arc report; exit 0 even when rules fail (report `pass` field) |
| `album history DIR` | revisions oldest first |
| `album export DIR --out FOLDER [--overwrite]` | writes NN-slug.mid/.mgl and manifest.json to FOLDER |

Error codes map: `ws.album.stale`, `ws.album.not_permitted` -> 7; `ws.album.export_*` -> 6; model errors -> 5.
