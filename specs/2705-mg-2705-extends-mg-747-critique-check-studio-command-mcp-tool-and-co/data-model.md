# Data model

- **Source entry**: `statement` (number), `label`, `reason`, `fact_id`, `metric`, `kind`, `measured`, `section`, `first_bar`, `last_bar`,
  `note` (`outside_the_score` or absent), `text` (one sentence). Absent parts are left out.
- **Citations**: `recorded` (number of ids given), `cited`, `uncited`, `unknown` (statement counts) and `statements`
  (`statement`, `cited_ids`, `unknown_ids`). `cited` + `uncited` + statements with only unknown ids = all statements. `unknown` counts
  every statement with at least one unknown id.
- **Labelled statement**: `id`, `song`, `text`, `label` (supported, contradicted, unsupported, not_checkable). Id unique.
- **Rate**: `count`, `total`, `rate` (absent value `null` when the total is 0), `ids`.
- **Rates**: `false_accept`, `false_reject`, `abstain`, `labels` (right label by given label), `statements`, `basis`.
- Rule: a result id has 1 to 128 characters from letters, digits, `_`, `-`, `.`, `:`; at most 4096 ids; no duplicates.
