# Data model: RP-185

- **Run folder** `out/experiments/<experiment>/<run-utc>[-n]/`: created once per `Songs(...)`; never reused.
- **Songs folder** `<run folder>/songs/`: arm subfolders plus `index.csv`.
- **Kept file** `songs/<arm>/<unit>_s<seed>[_n]<ext>`: ext `.mid`/`.midi` (kind `midi`) or `.mgl`/`.mgproj`
  (kind `source`, also used for a project-only song); sources share the kept song's stem; a folder source is
  `<stem>.project/`.
- **Index row**: file (relative to songs/, POSIX), kind, experiment, arm, unit, seed, model (empty offline),
  sha256 (file bytes, or folder line hash), command (optional argv summary).
- **Set-aside file**: `<stem>.<utc>[_n]<suffix>` next to the original; content unchanged.
- Invariants: no kept file is ever rewritten; rows are only appended; a missing song produces no row.
