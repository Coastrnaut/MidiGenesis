# Contract: `writtenTracks` in export_report.json and the shared rewrite lines

## export_report.json (schema `midigenesis.export_report`, version stays 1; additive key)
```json
"writtenTracks": [
  {"target": "full_composition.mid", "format": 1, "firstTempoBpm": 120.0, "tempoEvents": 1,
   "tracks": [{"index": 1, "name": "Song", "channel": null, "firstProgram": null, "programChanges": 0, "notes": 0},
              {"index": 2, "name": "bass", "channel": 2, "firstProgram": 33, "programChanges": 1, "notes": 64}]},
  {"target": "tracks/01-bass.mid", "readbackError": "midi.truncated: ..."}
]
```
Readers that do not know the key ignore it (version 1 readers read keys by name).

## Rewrite lines
`plannedExportRewriteLines(e)` == concatenation over files of `midiExportReportText(filename, report)`; the CLI's stderr for
`export-planned` and `midi-export` is unchanged byte for byte. The studio shows the same vector (split b).

## Planted fault (test only)
`PackageOptions::readbackFault = "export-readback-program-zero"`: program-change data bytes become 0 in written files.
