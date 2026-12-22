# Contract: midigenesis_ws import (MG-1829)

- `midigenesis_ws import song.json --into DIR [--format score] [--json]`: a score JSON becomes the main version; `--json` `main.score_hash` equals
  the exported version's score hash; `migration.from_format` is `score`.
- Refusal: `error: ws.import.score: this score JSON cannot be read (<reason>); export the song again with this version, or import its .mgproj or
  .mid file`, exit 2, DIR not created.
- `ws.import.format` message lists: mgproj, midi, mgl, songtext or score.
