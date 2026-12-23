# Contract: midigenesis_ws import (MG-1607)

- Zip: `error: ws.import.zip: '<file>' is a zip archive, which is not imported; unzip it and import each .mid, .musicxml, .mgproj or .mgl file
  (a .mgarchive opens with midigenesis_ws restore); nothing was created`, exit 2; `--json` `{"ok": false, "error": {"code": "ws.import.zip", ...}}`.
- Report (stderr, after warnings): `import report: <kind>: kept K, folded F, dropped D`, then `  dropped at track N tick T` lines, at most 20, then
  `  and N more`.
- `--json`: `"import_report": [{"kind": "...", "kept": K, "folded": F, "dropped": D, "places": [{"track": N, "tick": T}], "more": M}]`
  (track 1-based in output).
- Notation note (with `--estimate`): warning line `import.notation_inferred: key D minor (estimated from the notes), meter 3/4 (from the file),
  spelling flats (from the key)`.
- Limit messages: see data-model.md; codes unchanged.
