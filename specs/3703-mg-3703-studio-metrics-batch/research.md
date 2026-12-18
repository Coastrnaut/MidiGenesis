# Research: MG-3703 all-metrics batch table

## R1 How `analyze --all` produces its values
- Decision: reuse it exactly. `cmdAnalyze` (src/cli/main.cpp) loads with `loadAny` (MIDI via `midi::openSongFile` then
  `theory::completeOpenedSong`; `.mgproj`, song text and MusicXML by their loaders), takes `analysis::registryReport(c).values`
  (133 entries, registry order) and, with `--melody-track NAME`, replaces each baseline Melody-category metric by the
  value `computeMetrics` gives on a copy holding only that track with role Lead. The batch calls the same functions in
  the same order.
- Rationale: FR-004 demands equal values; sharing the code is the only proof that does not drift.
- Alternatives: start `midigenesis analyze` per file (rejected: FR-010); reimplement the loader in core (rejected: two
  copies could drift; the loader is moved into core instead and main.cpp calls it).

## R2 Number text
- Decision: write each value with `Json(value).dump()` (shortest round-trip doubles; the writer `analyze` prints with).
- Rationale: textual equality with the analyze output; the check program parses the analyze JSON and re-dumps each value,
  which is exact for shortest round-trip text.

## R3 Scorer digest
- Decision: sha256 of `mg.metrics_batch.v1\n` + `thisBuild().sourceCommit` + `\n` + `thisBuild().engineVersion` + `\n` +
  one `id\tversion\tfamily\tkind\n` line per registered metric (registry order).
- Alternatives: catalogue digest only (does not change with a metric code fix); binary hash (needs the executable path,
  platform-specific).

## R4 Threads
- Decision: `--jobs N` (1..16, default 1); workers take the next index from an atomic counter and fill a preallocated row
  vector; the text is built after all workers join. Analysis code has no mutable statics (searched src/analysis, theory,
  midi: only function-local constants), so concurrent `registryReport` calls are independent. The test compares
  `--jobs 1` and `--jobs 4` byte for byte.

## R5 `--list` is a global studio flag
- Decision: add `CommandRow::valueOptions`; `parse()` treats a listed option as taking a value for that row only. The
  mapping sets `params.list` to the string after the generic `--list` flag mapping.
- Alternative: rename to `--files` (rejected: the brief and ledger acceptance name `--list`).

## R6 Loader notes
- Decision: the batch sends loader notes and remarks to a discarded stream (6,000 files would flood stderr); the CLI
  keeps printing them to stderr as before.
