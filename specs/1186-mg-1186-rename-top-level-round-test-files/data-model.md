# Data model: MG-1186

- **PathMapRow** (`docs/lab/history-words/engineering-path-map.tsv`): `old_path` (tracked before, absent after),
  `new_path` (tracked after), `feature` (`MG-1186`). Header line `old_path\tnew_path\tfeature`. Append-only: rows are
  never edited or removed; each old path appears once; no new path appears twice.
