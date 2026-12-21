# Contract: `studio album stage`

`studio album stage --project DIR [--album TOKEN] [--out FILE [--overwrite]] [--json]`

Answer: `album` (number, token, hash, tracks), `record` (the record, `mg.album.stage/2`), `output` (format, bytes, sha256, written;
only with `--out`), `note`. The file is the canonical text without a line end.

| Refusal | Exit | When |
|---|---|---|
| `studio.refused.holdout_path` | 7 | the project, the song or the output file lies inside the sealed holdout or its backup |
| `ws.album.none` | 7 | the workspace has no album |
| `ws.album.token` | 2 | no such album revision |
| `studio.output.exists` | 7 | the file exists and `--overwrite` is not given |
| `studio.output.inside_project` | 7 | the file would lie inside the project |

`studio album stage --help` prints the options and one line for each record field.

The reader refuses a second-version record as the first one, and with `album_stage.not_canonical` when `key_outcome` does not
follow from the keys.
