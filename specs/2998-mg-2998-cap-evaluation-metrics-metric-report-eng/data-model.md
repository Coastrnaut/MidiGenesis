# Data Model: MG-2998 (`mg.metrics_batch.coverage/1`)

Header lines `# mg.metrics_batch.coverage/1`, `# scorer_sha256 <hex>`, `# rows <n> <songs|windows>`, `# table_sha256 <hex>` (of the table's bytes in the same run); then one line per registered metric in registry order:

| field | rule |
|-------|------|
| metric | registry id |
| eligible | ok rows with status "known" |
| missing | ok rows with another status (the unknown explanation) |
| not_scored | failed rows |
| failure_condition | the metric's recorded unknown condition, verbatim, non-empty |
| top_reason | most frequent explanation among missing rows, those that differ only in their numbers counted together under the smallest text; ties by smaller text; empty when missing is 0 |
| top_reason_count | its count, 0 when missing is 0 |

Invariant: eligible + missing + not_scored = n.
