# Data model: stored-critique manifest (MG-672)

## Manifest (`midigenesis.r6.critique_stored.v1`)

| Field | Type | Rule |
|---|---|---|
| schema, feature, r6_id | string | fixed values `midigenesis.r6.critique_stored.v1`, `MG-672`, `R6-160` |
| loader_version | string | the loader's `LOADER_VERSION` |
| census_file, census_sha256_lf | string | committed census path and sha256 over LF bytes; must equal the file on disk |
| basis | string | recorded data only, 0 USD, no provider call |
| provider_calls, usd | number | 0 |
| n_items, n_critique_texts | int | n_items = len(items); n_critique_texts = distinct record ids of items |
| small_n_note, labels_note, redaction_note | string | non-empty |
| items | list of Item | sorted by id |
| not_selected | list of NotSelected | sorted by (level, id) |

## Item

| Field | Rule |
|---|---|
| id | `MG-642:<stage>:<index>` unique |
| census_row.record_id | a record id yielded by the loader (kind `stage`) |
| census_row.source | a source id of the committed census |
| stage, stage_title, kind, index | `S5a`/`S5b`; title from the run's preflight; `critique`/`critic_diff`; 0-based |
| source_path, source_sha256 | loader record `file` and its loader hash; must equal the file bytes on disk |
| pointer | `/text#/findings/<i>` or `/changes/<i>` |
| item_sha256 | sha256 of canonical JSON (sorted keys, `,`/`:` separators, UTF-8) of the pointed object |
| facts | non-empty list of `{id, text, flagged}`, ids F1..Fn in S4 order |
| facts_source_path, facts_source_sha256 | the S4 record's file and loader hash |
| cited_fact_ids, unmatched_fact_ids | ids cited by the item; those absent from `facts` (kept, reported) |
| label, provider, model | loader label `recorded <model> <date>`, provider and model |
| redaction_note | non-empty |

## NotSelected

| Field | Rule |
|---|---|
| level | `record` (an MG-642 stage record) or `source` (a census source) |
| id | record id or source id |
| reason | non-empty |
