# Data model: MG-1517

- AssistantResult (existing) gains:
  - `songFile`: relative name of the song file the production export built (`<name>.mid`), empty when no production item ran.
  - `midiReport`: the MG-830 `SmfExportReport` of that file, as the production export returned it.
- Report text: `midiExportReportText(target, report)` = `export_report: <target> items=<n>` then the lines of
  `midiExportReportLines(report)`; empty when the report is empty.
