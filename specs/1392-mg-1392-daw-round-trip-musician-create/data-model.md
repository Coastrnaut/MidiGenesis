# Data model: imported version and run folder

## Imported version

| Field | Value |
|---|---|
| author | `import` (type: user) |
| kind | `manual_edit` |
| reason | `import midi NAME` |
| scope | `import midi NAME sha256=HEX score=HEX dropped=N` (the form the first import already writes) |
| parent | the branch head before the import |
| score | the file's content with the song's title |
| constraints | unchanged |
| plan | kept; an attached plan becomes detached with the reason text |

States: read file, check locks, compare with the current export, commit. A refusal at any point stores nothing.

## Run folder made from an export folder

| Path | Content |
|---|---|
| `inputs/<file>.mid` | byte copies of the song file and every stem, flat |
| `inputs/manifest.json` | `files` (name to SHA-256) and `smf_export_version`, both from `stems.json` |
| `jobs.tsv` | one line per file: input path, tab, report path (local paths for REAPER; not compared) |
| `reports/` | empty until REAPER has run |
