# Contract: sampled backend, preview and evidence tool

## Core (`midigenesis/export/fluidsynth.h`, namespace `mg::exporter`)

- `struct FluidApi { ... std::vector<std::string> missing() const; }`
- `Result<SoundFontInfo> inspectSoundFont(const std::string& path, std::uint64_t maxBytes = 1ull << 30)`
- `const SoundFontEntry* findApproval(const std::vector<SoundFontEntry>&, const std::string& sha256)`
- `class FluidSynthBackend : public SynthBackend` — ctor `(std::shared_ptr<const FluidApi>, FluidSynthConfig, std::string soundFontSha256)`; `name()` = `fluidsynth-<version>/<sf file name>#<sha256[0..12)>`; `render()` errors: `fluidsynth.unavailable`, `fluidsynth.settings_failed`, `fluidsynth.synth_failed`, `soundfont.load_failed`, `audio.bad_rate`, `audio.too_long`.
- `InstrumentIdentity instrumentIdentity(const SynthBackend&, const Track&)`
- `Result<Composition> makeInstrumentPreview(const Composition&, const PreviewRequest&)` — errors `preview.no_track`, `preview.bad_program`.

## Service (`midigenesis/qt/fluidsynth_loader.h`, namespace `mg::qt`)

- `Result<std::shared_ptr<FluidSynthLibrary>> FluidSynthLibrary::load(const QString& absolutePath)`
- `struct AudioBackendSettings { QString library, soundFont; double gain; static load/save(QSettings&) }`
- `QString userSoundFontManifestPath()`; `Status recordSoundFontApproval(path, info, license, approver)`
- `BackendResolution resolveBackend(const AudioBackendSettings&, const QStringList& manifestFiles)`

## Studio

Dock "Instrument preview" (objectName `instrumentPreviewDock`) with controls (objectName → accessible name):
`previewTrack` "Preview track", `previewProgram` "General MIDI program", `previewMode` "Preview mode",
`previewPlay` "Preview instrument", `previewStop` "Stop preview", `previewApplyProgram` "Apply program to track",
`fluidLibraryPath` "FluidSynth library path", `fluidLibraryBrowse` "Browse for FluidSynth library",
`soundFontPath` "SoundFont path", `soundFontBrowse` "Browse for SoundFont", `soundFontLicense` "SoundFont license",
`soundFontApprover` "SoundFont approver", `soundFontApprove` "Record SoundFont approval",
`backendApply` "Apply audio backend settings", `backendStatus` "Audio backend status".

## Evidence tool (`fluidsynth_tool`, Qt-side, not shipped)

`fluidsynth_tool render --library <dll> --soundfont <sf2> --manifest <json> --out <dir> [--pieces 3]` → writes
`piece-N.wav`, `preview-N.wav` and `report.json`; prints `fluidsynth_tool: OK pieces=N nonsilent=N` and exits 0
only when all renders used FluidSynth and are non-silent. `fluidsynth_tool selftest --library <fake dll>` for the
default suite.
