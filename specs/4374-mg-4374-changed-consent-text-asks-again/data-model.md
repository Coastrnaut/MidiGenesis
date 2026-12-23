# Data model: A changed consent text asks again (MG-4374)

No field is added. `cli-route.json` (schema `mg.studio_cli_route/1`), `consents.<song id>`:

| Field | Use now |
|---|---|
| `cli_version`, `model` | must fit the program and the chosen model (unchanged) |
| `accepted_at` | shown nowhere, kept |
| `wording_sha256` | **new rule**: must equal the SHA-256 of today's text filled with this entry's `cli_version` and `model` |
| `withdrawn` | true: does not count (unchanged) |

An entry counts when all four rules hold. An entry that does not count stays as it is until a new yes for that song replaces it.
