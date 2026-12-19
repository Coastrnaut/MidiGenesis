# Research: MG-1517

- Decision: compare against the real `midigenesis midi-export` binary in a CMake script, and drive the assistant through a
  `mg_core_tests` mode. Rationale: the AC names the command; the dialog adds no file of its own (it calls `runAssistantExport`).
  Alternatives: a Qt dialog test (needs a window and a file dialog; the dialog's file set is the core's), a core-only comparison
  with `exportProductionMidi` (would not catch a CLI option drift).
- Decision: one function `midiExportReportText(target, report)` returns the lines `printMidiExportReport` prints, and the printer
  uses it. Rationale: one source for both surfaces, so the lines cannot drift. Alternative: format again in the dialog (two copies).
- Decision: the test song has two overlapping notes of the same key on one track, so the SMF writer rewrites one (MG-830 line) and
  the report is not empty. Rationale: an empty report would compare equal trivially.
