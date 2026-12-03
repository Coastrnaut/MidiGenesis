# Contract: album core (mg_core)

Header `include/midigenesis/composer/album.h`, namespace `mg::album`. Pure, deterministic, no Qt, no network, no file
I/O.

- `Result<Album> albumFromJson(const Json&)`, `Json albumToJson(const Album&)`, `std::string canonicalAlbum(const Album&)`,
  `std::string albumHash(const Album&)` (SHA-256 hex of canonical bytes), `Status validateAlbum(const Album&)`.
  Errors: `ws.album.schema`, `ws.album.field`, `ws.album.text`, `ws.album.track`, `ws.album.bible`, `ws.album.key`,
  `ws.album.size`.
- `Result<AlbumKey> parseAlbumKey(std::string_view)`; `int keyFlowDistance(const AlbumKey&, const AlbumKey&)` (0..6).
- `std::optional<double> planEnergyOf(const mgl::Document&)`.
- `TrackReadings measuredReadings(const Track&, const Composition&, const mgl::Document* plan)`;
  `TrackReadings plannedReadings(const Track&)`.
- `std::vector<std::string> templateSlots(std::size_t n)`.
- `ArcReport checkArc(const Album&, const std::vector<TrackReadings>&)` (readings in album order).
- `SequenceResult sequenceAlbum(const Album&, const std::vector<TrackReadings>&)` (order = indices into album tracks,
  method exhaustive|local_search, report of the chosen order); `Album applySequence(const Album&, const SequenceResult&)`.
- `Json arcReportToJson(const ArcReport&)`, `Json readingsToJson(const TrackReadings&)`.
- `std::string trackFileStem(std::size_t position, const Track&)` (`NN-slug`).
- `Result<std::vector<ExportFile>> exportBundle(const Album&, std::string_view revisionToken,
  const std::vector<ExportTrackInput>&, const ArcReport&)`: one .mid and .mgl per track in album order plus
  manifest.json; `ws.album.export_plan` when a track has no plan, `ws.album.export_track` when a track has no song.

Header `include/midigenesis/workspace/album_store.h`, namespace `mg::ws`:

- `AlbumService(WorkspaceService&, IdGenerator& = processIdGenerator(), Clock = {})`.
- `head()`, `history()`, `commit(album, baseToken, reason, actor)`, `addTrack(baseToken, track, envelope, reason, actor)`,
  `readings(album)`, `exportInputs(album)`.
- Errors: `ws.album.stale`, `ws.album.not_permitted`, `ws.service.read_only`, `ws.album.branch`, `ws.album.corrupt`,
  model errors, service and store errors. Any error stores nothing.
