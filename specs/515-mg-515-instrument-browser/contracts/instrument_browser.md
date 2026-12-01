# Contract: instrument browser (MG-515)

Core (`midigenesis/export/instrument_browser.h`):
- `gmFamilyName(int)`
- `gmPrograms()`
- `searchGmPrograms(query, family=-1)`
- `makePitchPreview(PitchPreviewRequest)`
- `setTrackInstrument(Composition&, StableId, int)`

GUI (`InstrumentBrowserPanel`):
- `setQuery`, `setFamily`, `resultCount`, `selectedProgram`, `selectProgram`
- `previewPitch(pitch=-1)`, `stopPreview`, `applyToTrack(QString*)`, `statusText`, `previewCount`

Object names, each with an accessible name:
- `instrumentSearch`, `instrumentFamily`, `instrumentResults`
- `instrumentPreviewPitch`, `instrumentPreviewPitchName`, `instrumentPreviewPitchButton`, `instrumentStopPreview`
- `instrumentTrack`, `instrumentSetTrack`, `instrumentBrowserStatus`

MainWindow: dock `instrumentBrowserDock`, action `actionInstrumentBrowser`, `instrumentBrowser()`.
