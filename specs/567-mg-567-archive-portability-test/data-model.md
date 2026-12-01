# Data model: MG-567

No stored data changes.

| Entity (test) | Fields | Rules |
|---|---|---|
| Canonical state | `fingerprint` (MG-356), `history` (MG-390 manifest JSON), `music` (revision id -> canonical score JSON) | one JSON text; events and transcripts excluded |
| Helper output | `profile <USERPROFILE>`, `transcripts <n>`, `canonical <json>` | exit 0 on success, 2 with `error <stage> <code>` |
| Forbidden archive bytes | fake key, `sk-ant`, transcript plaintext, first 32 ciphertext bytes, source folder path (two forms), home path (two forms) | none present |
