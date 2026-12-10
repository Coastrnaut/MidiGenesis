# Contract: first-song flow and Compose page export (MG-1074)

## Qt-free (`include/midigenesis/shell/simple.h`)
- `bool FirstSongFlow::exportAvailable() const` - see data-model.md.
- `keyboardGuide(createKey, saveKey, helpKey, exportKey = {})` returns steps `describe, create, export, save, help`
  (export inserted after create; the export step's key is `exportKey`).

## Page (`SimpleComposePage`)
- `QPushButton* exportButton() const` - objectName `simpleExportMidi`, text and accessible name "Export MIDI", visible
  iff `flow().exportAvailable()`, in the Tab order right after the next/alternative buttons.
- `void setExportFolderProvider(std::function<QString()>)` - empty result = cancelled; unset = the window's export
  folder provider (`MainWindow::setExportFolderProvider`, also used by File > Export production MIDI and Export bundle),
  else the folder dialog.
- Page key: a QShortcut on the page (context WidgetWithChildrenShortcut, `mgKeyId` `compose.export`, `mgKeyScope`
  `page:composePage`, default Alt+X) presses Export MIDI when it is visible and enabled.
- `bool exportMidi()` - refused (false, message, nothing written) when no song is available or a job is running;
  otherwise calls `MainWindow::exportProductionMidiTo(folder, title)`.
- Status line `simpleExportState` (QLabel): one of
  - "Exported <file name>.mid to the folder you chose." (file name only, no path)
  - "Export cancelled; nothing was written."
  - "Not exported: <writer message>. Nothing was written and the song is unchanged." (includes the existing-destination
    refusal)
- Export never changes the document's song, revision, selection or locks.
