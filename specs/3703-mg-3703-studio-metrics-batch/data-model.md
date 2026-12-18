# Data model: MG-3703

- **BatchEntry**: `text` (entry as written in LIST, tabs/CR stripped by the parser), `path` (resolved against the list
  folder). Unique by `text`; order = LIST order.
- **LeadMap**: `text -> track name`; every key is a BatchEntry text; each key once; track name non-empty.
- **BatchRow**: `entry`, `sha256` (empty when unreadable), `leadTrack` (empty when unmapped), `status` (`ok` or
  `error: io|parse|melody-track: <message>`), `cells[i]` = optional value text, `statuses[i]` = `known` | unknown
  explanation | `not scored`, i in registry order.
- **Table**: header `file sha256 scorer_sha256 lead_track row_status <id>... status:<id>...`; one line per BatchRow;
  tabs/CR/LF inside a cell become spaces; lines end with `\n`.
- **Summary** (stdout JSON): schema `mg.metrics_batch.summary.v1`, rows, scored, failed, metric_count, scorer_sha256,
  source_commit, jobs, out, interpretation.

Row status transitions: unread -> `error: io`; read but not loaded -> `error: parse`; loaded, lead refused ->
`error: melody-track`; otherwise `ok`.
