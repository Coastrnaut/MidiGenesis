# Contract: Back up, archive and restore a song from the command line

| Command | Exit |
|---|---|
| `backup DIR [--label TEXT] [--into FOLDER] [--json]` | 0; 2 label; 3 not a song, not writable; 7 in use |
| `export DIR --out FILE.mgarchive [--format archive] [--overwrite] [--json]` | 0; 2 with `--branch` or `--revision`; 3; 7 exists, in use, inside the song |
| `restore SOURCE --into NEWDIR [--json]` | 0; 2 no source kind; 3 not found, not writable; 5 damaged; 7 target exists or lies inside the folder of a song |

Both copies print `left out: ...` (stored AI transcripts; an archive also leaves out AI drafts that were refused or not accepted).

JSON: `ok`, then `backup`, `label`, `leftOut`, `bytes`, `sha256` or `format`, `leftOut`, `bytes`, `sha256` or `workspace`, `directory`, `versionsChecked`.
