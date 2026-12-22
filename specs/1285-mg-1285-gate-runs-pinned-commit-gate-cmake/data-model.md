# Data model: MG-1285

| Item | Field | Rule |
| --- | --- | --- |
| Gate manifest, `build` block | `gate_script_sha256` | text, 64 lower-case hexadecimal digits; after `commit` and `clean_tree` |
| Evidence rule | start date | `20261224T000000Z`; compared as text with the manifest's `run_id` when that has the same form |

A run has these states: called, pinned, handed over (at most once), stepped, finished. A refusal ends it before "stepped".
