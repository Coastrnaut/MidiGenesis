# Contract: MG-2319

## export_report.json
Adds, after `musicxmlStructure`:
```json
"interchange": {"level": "read_back", "schema": "not checked by the product",
  "structure": {"run": true, "issues": 0},
  "read_back": {"run": true, "ok": true, "notes": 12, "kept": 12, "losses": 1, "error": ""}}
```
`version` stays 1 (an added key; readers ignore unknown keys).

## score.musicxml
- `<note attack="N">` on the first piece of each note whose performed onset is N ticks from its written onset.
- `<direction placement="above"><direction-type><words>legato</words></direction-type></direction>` before the first note
  of each legato run (per part, voice 1).

## ws reimport DIR FILE
- FILE ending `.musicxml` / `.xml` (any case): read as a score. Exit codes and refusals as for MIDI: `ws.import.read`,
  `ws.reimport.locked`, `ws.reimport.unchanged`, `ws.cli.inside_workspace`.
- Text: `imported musicxml <file> as version #N on branch <b> by import (version #M <rev> is kept)`.
- JSON: unchanged keys; `author` "import"; reason recorded `import musicxml <file>`.
