# Data model: MG-160 MGL preview and dry run

- **PreviewOptions**: `registry` (null = builtin), `base` (const Composition*), `limits` (CompileLimits).
- **ResourceEstimate**: `bars`, `ticks`, `seconds`, `tracks`, `sections`, `activeCells`, `engineCells`, `themeCells`, `mutedCells`,
  `chords`, `patchOps`, `noteOps`, `themeNotes` (exact), `engineNoteUpperBound` (32 × beats per engine cell), `noteUpperBound`,
  `withinLimits`.
- **PlannedChange**: `kind` (section | track | chords | regenerate | retile | retain), `detail` (added | removed | changed | ""),
  `track`, `section`, `start`, `end` (ticks), `engine`, `count`, `path` (plan pointer or "/ops/i").
- **PreviewReport**: `ok`, `diagnostics`, `estimate`, `changes`, `planPaths` (transaction dry run), `revision` (dry run: the
  project revision checked).
