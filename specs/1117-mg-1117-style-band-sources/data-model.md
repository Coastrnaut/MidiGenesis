# Data model: MG-1117

- **pins.json** (`tests/fixtures/style-bands/literature/pins.json`): `{ "schema": "mg.style_band_lit_pins.v1", "files": [ { "name": "C13.json", "commit": <40 hex>, "path": "docs/lab/paper/evidence/literature/C13.json", "sha256": <64 hex> }, ... C15, C16 ] }`. Exactly 3 entries; names unique; each copy's sha256 must match.
- **Base output** (`tests/repo_check/fixtures/style-band-sources/base-output.txt`): the check's stdout followed by a final line `exit=<code>`.
