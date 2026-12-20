# Data model: MG-1530

- `gen::ComposeRequest::boundaryMelody` (bool, default false). JSON `"boundaryMelody": true` only when on.
- Song metadata `melody_endings` = `boundary` when the mode ran.
- `gen::ComposeReport::notes`: one line per section changed, "section <label>: <track> ending held (<pitch>, <n> notes removed)".
- `exporter::TrackLossPreview { int track; std::string trackName; std::vector<std::string> defaults; std::vector<std::string> missingControllers; }`
- `exporter::LossPreviewOptions { bool programChanges = true; bool excludeMuted = false; bool score = false; }`
- `exporter::LossSummary { int midi = 0; int musicxml = 0; int keyNames = 0; }` with `total()`.
