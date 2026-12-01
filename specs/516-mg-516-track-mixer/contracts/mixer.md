# Contract: track mixer (MG-516)

Core: `midigenesis/export/mixer.h` (see the header comments). Errors: `mixer.no_track`, `mixer.locked`, `mixer.bad_value`. `audibilityName` returns audible, muted, preview_muted, soloed_elsewhere or empty.

GUI: `TrackMixerPanel`:
- song edits: `setMute`, `setSolo`, `setMidiVolume`, `setMidiPan` (each `(id, value, QString*)`)
- preview edits: `setPreviewTrim`, `setPreviewMute`, `resetPreview`
- `previewMix()`, `stateText(id)`, `table()`, `statusText()`
- signal `previewMixChanged()`

Object names: `trackMixer`, `mixerLegend`, `mixerTable`, `mixerResetPreview`, `mixerStatus`. MainWindow: `trackMixerDock`, `actionTrackMixer`, `trackMixer()`.
