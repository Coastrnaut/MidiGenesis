# Research: drag refusal and engine overlaps

- Decision: refuse in the view before the scene is replaced. Rationale: `setScene` and `setEditScope` cancel a gesture silently for
  many reasons; only the caller knows that the track changed. Alternative: let the release reach the sink, where
  `pianoroll.scope_changed` refuses; rejected because the gesture is already gone by then.
- Decision: the note comparison after export uses counts per pitch plus the export report. Rationale: the writer (version 3) keeps the
  number of notes but shortens or delays some, and reports each (`SmfExportReport::rewrites`).
- Decision: the plan comparison starts from the file, as a person would. `decompileMidi` then compile then `foldOverflowLanes`.
