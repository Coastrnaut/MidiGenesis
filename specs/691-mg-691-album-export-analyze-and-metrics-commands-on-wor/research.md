# Research: MG-691

## R1 - What is "the studio export" of a revision?
- Decision: the mg_core functions the studio GUI calls: song MIDI = `midi::writeSmf(midi::compositionToSmf(c))` (the
  production MIDI song file with default options is byte-identical to it, production_midi.h), MusicXML =
  `exporter::toMusicXml(c).xml` (score.musicxml of the bundle), project = `projectText(c)` (StudioDocument::save),
  package = `exporter::exportBundle(c, request, parent, name, BundleOptions{})` (MainWindow::exportBundleTo), archive =
  `ws::exportArchive(store, ArchiveRequest{}, sqliteStoreOpener())` (StudioDocument::exportArchive).
- Rationale: identical functions give identical bytes; the test compares against direct calls on
  `snapshotAt(token).envelope.score`.
- Alternatives: re-implementing writers in the CLI (rejected: two writers can drift).

## R2 - Compose request for the package
- Decision: none (nullptr). A workspace revision stores no compose request, and the studio passes none for a workspace
  song without one; `generation_settings.json` then says not reproducible from a request, exactly as the studio.
- Alternatives: reconstructing a request from metadata (rejected: invented provenance).

## R3 - Archive reproducibility
- Decision: archive is not byte-reproducible (archive id and creation time inside); the manifest records the revision
  token, content hash, and the archive's SHA-256; verification is the archive's own inspection, which exportArchive
  already runs. `--clock` is passed as `ArchiveRequest::now` so the time is fixed when asked.
- Rationale: the archive format owns its identity fields (MG-353); changing it is out of scope.

## R4 - Analyze without --all, and metrics
- Decision: `analyze` without `--all` = the registry report restricted to the ids of `analysis::computeMetrics` (the
  39-metric baseline of legacy `midigenesis analyze`), same entry shape; `metrics` = compact id->value map. Both read
  `registryReport` only (core.r6_registry_report forbids direct `computeAllMetrics` in src/cli).
- Alternatives: separate baseline format (rejected: two shapes).

## R5 - Seeds over an explicit list
- Decision: `seedVariance(realise, n)` with a realiser that maps call index i to the i-th listed seed, then the result's
  `seeds` replaced by the listed values; realisation = `mgl::compile(plan, {seed})` of the revision's attached plan
  (the same compile the MGL import uses). Detached or no plan: `studio.validation.no_plan` (5).
- Alternatives: a second aggregation (rejected: one engine).

## R6 - Album palette result
- Decision: per album track with a song version: collect `program` of every pitched, non-drum track (role not Drums,
  channel not 9) with at least one note; pass when all are in the bible palette program set; fail lists the off-palette
  programs; not_applicable when the palette is empty or no song version. Album-level `unused_parts`: palette parts whose
  program no track uses. Descriptor/guard, not quality.
- Alternatives: putting it in mg_core album.h (deferred: no other caller yet; reversible).

## R7 - Album base token
- Decision: `--album-base` optional, default = the album head read in the same command; the album store still re-reads
  the head inside its write transaction, so a concurrent change is refused (ws.album.stale, 7). Reversible lead decision.

## R8 - Album commands on hosts without a persistent store
- Decision: `needsPersistentStore = true` for the whole album group (an album in a throw-away memory workspace is
  useless); the Qt-free host refuses with exit 7. Tests use an in-process test host whose `openProject` returns a
  shared `MemoryWorkspaceStore`.
