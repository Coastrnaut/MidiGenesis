# Data model: MG-1787

## Format extension table
| Format | Accepted extensions (lower case) |
|---|---|
| mid | .mid, .midi |
| mgproj | .mgproj |
| json | .json |
| archive | .mgarchive |

Rule: with `--format F`, the target's last extension, lower-cased, must be in row F; otherwise refuse (exit 2, nothing written).
Without `--format`, the row whose extensions hold the target's extension gives the format (unchanged).
