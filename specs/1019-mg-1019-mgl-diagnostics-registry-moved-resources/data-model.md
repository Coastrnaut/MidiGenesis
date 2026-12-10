# Data model: MG-1019

- Manifest row: `{"id": "mgl.diagnostics", "kind": "mgl.diagnostics", "path": "resources/mgl/diagnostics.json",
  "schema_version": 1, "sha256": <LF digest>, "consumer": "mg_core_tests", "mode": "data"}`.
- Registry shape accepted by the taxonomy: JSON object; `codes` array; every entry an object with a string `code`.
  Errors: `<file>: not valid JSON`, `<file>: no codes array`, `<file>: codes[<i>] has no string code` (i 1-based).
