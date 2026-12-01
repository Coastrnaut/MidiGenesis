# Data model: MG-524 Export assistant

## AssistantChoice

| Field | Default | Rule |
|---|---|---|
| songMidi | true | Writes `<name>.mid`. |
| trackMidi | true | Writes `stems/NN-<track>.mid` for each non-empty track. |
| stemMetadata | true | Writes `stems.json` and `daw_import_checklist.md`. |
| audioPreviews | false | Writes `audio/<name>.wav` and `audio/NN-<track>.wav`. |
| name | song title | Made safe with `safeFileName`. An empty title becomes "Untitled". |

At least one of the four flags must be true. Otherwise the export is refused with `export.nothing`.

## AssistantPlan

- **directory**: `<folder>/<name>`.
- **files**: a list of entries `{relative, kind, exists}`. They appear in this order: song, stems, metadata, audio.
- **existing**: the relative paths whose `exists` flag is true.

## AssistantResult

- **plan**: the plan the result was produced from.
- **written**: every file written. Each one is either new or replaced.
- **replaced**: the subset of `written` that replaced a file that already existed.
- **cancelled**: true when the overwrite confirmation was declined. Nothing is written in that case.
- **audioError**: empty unless audio rendering failed. MIDI files are still written when audio fails.

## Errors

| Code | Cause |
|---|---|
| `production.no_parent` | The parent folder does not exist. |
| `production.empty` | The song has no notes. |
| `export.nothing` | No choice is selected. |
| `export.plan_mismatch` | The production export's file list differs from the plan. |
| `export.io` | A copy or write failed. |

The staging folder is removed on every path, including failures.

## Persistence

Per-user settings under `export/assistant/*` store the four flags and the folder.
