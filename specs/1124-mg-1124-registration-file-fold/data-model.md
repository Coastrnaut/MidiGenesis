# Data model: MG-1124

- **Locator row**: `| path | commit (40 hex) | blob (40 hex) | sha256 (64 hex) | new home |` under `## Locator table` (MG-1123 grammar); the 5 rows carry the last commit that holds the files.
- **Registration result line**: `REGISTRATION-FOLDED <path> (locator <commit10>)` (counted unchanged), `REGISTRATION-CHANGED <path> (removed|changed|added since <base10>)` (fail).
- **Fixture copy**: `tests/fixtures/registration/<name>.frozen`, bytes equal to the base blob; `pins.json` `{ "<name>": "<sha256>" }`.
- **Approval entry**: path, owner's words verbatim, time (EST), session.
