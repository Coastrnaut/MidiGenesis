# Contract: MG-1071

## motif_develop.h (mg::gen::motif)
- `SourceSelection::voice` (`VoiceChoice`, default per R4); refusal `motif.selection_ambiguous`, message lists
  `highest: <low>-<high> (<n> notes); lowest: <low>-<high> (<n> notes)`.
- `Status checkLandingConflict(const Composition&, StableId track, Tick landingTick, int landingDegree, bool hard)`.
- `Result<AuditionPair> makeAuditionPair(const Composition& base, const NoteFigure&, const std::vector<Note>& variation,
  std::uint64_t seed)`.

## export/audition_pair.h (mg::exporter)
- `Status writeAuditionPair(const gen::motif::AuditionPair&, const std::string& outDir)` - refuses an existing
  non-empty `listen/` or `key/` (no overwrite): `export.audition.exists`.

## mgl
- `CompileOptions::developmentFoldDiagnostics` (bool, default false).
- `std::vector<ThemeItem> developStatement(..., const KeySignature&, int* folded)`; 4-argument form unchanged.
- Warning `mgl.compile.development_fold`: "theme <name> statement <k>: DEVELOPMENT <dev> folded <n> pitch(es) by
  octaves into 0..127", path `themes/<i>/development`, location = theme location.

## MCP melody.vary output
- New property `relation`: `{"kept":int,"changed":int,"added":int,"removed":int,"contour_kept":bool,
  "inside_span":bool}` (all required inside the object); every other output field unchanged.
