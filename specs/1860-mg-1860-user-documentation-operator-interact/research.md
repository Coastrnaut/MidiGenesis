# Research: MG-1860

## Mapping of the planned rows

Decision: each planned row maps to the studio command (from `midigenesis_ws studio --help --json`) that does the same
effect headless; rows with none name MG-3783.

| Row | Coverage after |
|---|---|
| action:actionConnectAi, dialog:ProviderHandoffDialog | studio:provider select |
| dialog:ConsentDialog, dialog:QMessageBox:Consent needed | studio:consent record |
| dialog:PayloadInspectorDialog, dialog:QMessageBox:Send again | studio:provider send |
| dialog:QFileDialog:Load key file | studio:keys import |
| action:actionExportAssistant, action:actionExportProductionMidi, dialog:ExportAssistantDialog, the five export file dialogs | studio:export |
| dialog:QFileDialog:Export evaluation | studio:analyze |
| midigenesis analyze | studio:analyze |
| midigenesis export, midi-export; midigenesis_ws export | studio:export |
| midigenesis_ws album add-track, check, export, sequence | studio:album add-track, album check, album export, album sequence |
| MCP evaluate.metrics | studio:metrics |
| MCP export.midi, export.musicxml (via export.*) | studio:export |
| MCP metrics.catalog | studio:metrics card |
| midigenesis render; midigenesis_ws album history, metrics, set, show; MCP export.audio_preview, export.lanes, metrics.styles | planned:MG-3783 |

Rationale: the ledger split (owner decision 322) moved the rows that need new commands to MG-3783; the rest already have
commands. Alternatives: map `export.lanes` to `album export-lanes` (rejected: the lead's split lists it for MG-3783, the
MCP tool works on one song, the studio command on an album layout).

## Passed-feature rule

Decision: read the ledger's `state` per feature and refuse a planned value whose feature is `pass`; check every
`planned_commands` entry, used or not. Rationale: the AC names it; unused stale entries are the same false claim.
Alternatives: warn only (rejected: the AC says the audit fails).

## Acceptance test planting

Decision: a scratch root with copies of the five inputs. Rationale: never edits committed files; the check already takes
`--root`. Alternative: a self-test only (rejected: the AC wants the real audit exercised).
