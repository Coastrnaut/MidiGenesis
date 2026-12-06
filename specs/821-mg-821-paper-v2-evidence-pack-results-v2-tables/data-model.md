# Data model: Results v2 tables

- **Table spec** (`midigenesis.r6.table_spec.v1`): id (file stem), title, entries (`"all"` | [E-ids]), columns
  [{heading, field in {id, title, weight, family, outcome, n, estimate, interval, mde, p_raw, adjusted_p, reason,
  label}, places (int, numeric fields)}], numbers [field in {estimate, interval, mde, p_raw, adjusted_p, n,
  outcome}].
- **Row**: registry row + adjusted_p (family table) + n + label; outcome `not_run` when no result.
- **Fragment**: `<!-- r6:table <id> sha256=<hex> lineage=<id> -->`, LF content, `<!-- /r6:table <id> -->`.
- **Number line**: `- E-NN/<field>: <!-- r6:num E-NN/<field> -->value`.
