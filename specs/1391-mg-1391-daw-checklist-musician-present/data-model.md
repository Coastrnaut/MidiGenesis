# Data model: recorded DAW import

`tests/daw/records/reaper-import-2026-12-01.json`:

| Field | Type | Value now |
|---|---|---|
| `schema` | text | `mg.daw_import_record/1` |
| `daw` | text | `REAPER` |
| `version` | text | `7.86` |
| `date` | text, YYYY-MM-DD | `2026-12-01` |
| `method` | text | `automated script import, no person` |
| `files` | number | 41 |
| `smf_export_version` | number | 2 |
| `checks` | list of text | `track names`, `notes`, `programs`, `controller lanes`, `tempo and time signatures`, `markers` |
| `source` | text | `docs/lab/reference/guides/daw-compatibility.md` |

Rule: every field except `schema` and `source` appears in the checklist paragraph with exactly this value. `checks` is compared as
an ordered list. An unknown or missing field fails the test.
