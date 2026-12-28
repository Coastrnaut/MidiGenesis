# Contract: `studio album export --overwrite` and changed files (MG-4478)

| Case | Outcome | Text (owner wording) |
|------|---------|-----|
| One changed file not named in `--replace-changed` | `studio.output.exists`, exit 7, nothing written (dry run too) | "'<name>' changed since the last export and was kept; nothing was written. Name it with --replace-changed to replace it" |
| Several changed files not named | as above | "'<name>', '<name>'[, '<name>'][ and <N> more] changed since the last export and were kept; nothing was written. Name them with --replace-changed to replace them" |
| All changed files named | exported as before; the named files are replaced | (none) |
| No changed files | exported as before | (none) |
| No `--overwrite` | unchanged: any existing name is refused as today | (existing text) |
| No readable old manifest | every existing album file counts as changed | (as the first row) |

Parameter: `replace_changed` (string, comma-separated names), CLI `--replace-changed NAME[,NAME...]`.
Planted tests: ALB-S1 (changed file kept; plant: name only compared), ALB-S2 (unchanged replaced), ALB-S3 (named file
replaced; plant: option ignored), ALB-S4 (unlisted file kept), ALB-S5 (a listed file saved under other letter case, on a
drive that ignores case, counts as changed and is kept).
