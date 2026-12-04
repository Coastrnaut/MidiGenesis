# Research notes: MG-546 Database scale

Sources: S758 (SQLite, EXPLAIN QUERY PLAN), S759 (SQLite, query optimizer overview); S750 reused for peak memory.
Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S758 EXPLAIN QUERY PLAN | SCAN reads all rows, SEARCH a subset via index/rowid; TEMP B-TREE means a sort; format not stable | The engine's own plan shows whether a lookup stays bounded as history grows | Timing at two sizes only; reading the schema | `perf.workspace_scale_smoke`, `perf.workspace_scale_record` |
| S759 Optimizer overview | Equality on a left-most index prefix; ORDER BY satisfied from an index skips the sort | Index (equality column, order column) removes scan and sort | Query rewrites; in-memory caches | `test_workspace_schema.py` 0007 test |

## What was found and fixed

On schema 6 (`.autonomy/evidence/MG-546/red-phase.log`) four store lookups on tables that grow with history read or
sorted the whole table: the latest checkpoint of a branch (temporary sort of all its checkpoints), the latest event of a
kind (scan of all events; run at every open for the durability event), proposals by status (scan) and the newest
decisions (scan plus sort). Migration `0007_history_indexes.sql` (additive: four indexes, nothing else; pinned by
SHA-256; schema version 7) makes all 19 profiled statements search an index or key, or page in key/index order with a
LIMIT; the only remaining temporary sort orders the task dependencies of one session (bounded by that session).
Existing schema-6 and schema-4 workspaces upgrade in place with unchanged rows (`test_workspace_schema.py`,
`test_workspace_sqlite`).

Migration numbering: 0007 was free on main at the time; if another branch also adds a 0007, the lead renumbers at
merge (migrations are matched by version and pinned by hash).

## Measured on this host (`.autonomy/evidence/MG-546/scale.json`, `scale.log`)

Intel Core i9-14900K, Windows 11, Qt 6.11.1 with SQLite 3.53.0, Release; CPU load 0.23 before / 0.31 after. Versions of a
300-note, 16-bar seven-track song; one session per 50 versions, one task and candidate per version, a proposal and
decision every tenth.

| | 1,000 versions | 5,000 versions |
|---|---:|---:|
| build (s) | 4.7 | 22.9 |
| database file (MB) | 15.6 | 76.5 |
| open (ms) | 1.31 | 1.35 |
| history page of 100, p95 (ms) | 2.11 | 2.07 |
| old version, verified read, p95 (ms) | 0.69 | 0.94 |
| latest checkpoint, p95 (ms) | 0.028 | 0.050 |
| tasks of a session, p95 (ms) | 0.16 | 0.32 |
| candidate by id, p95 (ms) | 0.028 | 0.052 |
| pending proposals page, p95 (ms) | 0.78 | 1.23 |
| decisions page, p95 (ms) | 0.19 | 0.19 |
| events page, p95 (ms) | 0.14 | 0.13 |
| commit of one version, p95 (ms) | 3.60 | 3.73 |
| peak working set of the probe (MB) | 18.1 | 20.2 |
| write-ahead log, max during build (MB) / after TRUNCATE fold | 4.2 / 0 | 4.3 / 0 |
| rows identical after reopen, fold, maintenance; versions verified | yes; 1,001 | yes; 5,001 |

Peak memory ratio 5,000 / 1,000 = 1.117 (bound 1.25: met). The write-ahead log stays near 4 MB because the engine's
automatic fold runs during building; an explicit TRUNCATE empties it. No row of any history table was removed.

## Tests

- `perf.workspace_scale_checker` (fixtures, negatives: a scan, pruned history, non-empty log after the fold, a wrong
  memory label), `perf.workspace_scale_smoke` (60 and 120 versions built fresh; every statement must be indexed - this
  is the plan check the plan called perf.workspace_scale_plans), `perf.workspace_scale_record` (the recorded report),
  `test_workspace_schema.py` (0007 pinned, additive, upgrade with unchanged rows, plans use the new indexes),
  `core.workspace_schema_standalone`, `test_workspace_sqlite` (schema-4 workspace upgrades to 7).

## Limits

- One host; the song is small per version so 5,000 full versions fit in 76 MB; larger songs grow the file linearly
  per version (content-addressed blobs; MG-548 covers memory/storage budgets).
- Plan text depends on the SQLite version (recorded); the check tolerates wording.
- Two lookups still grow mildly with history (tasks of a session 0.16 -> 0.32 ms, pending proposals 0.78 -> 1.23 ms)
  although their plans search indexes; not investigated further.
