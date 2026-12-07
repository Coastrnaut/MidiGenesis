# Data model: MG-911

| Entity | Fields | Rules |
|---|---|---|
| Entry | id, number, text, fields, sha256, weight, family, moves, support_rule | experiments-file order |
| Member | id, weight, family, moves, support_rule, threshold, outcome, status, reason, p_raw, p_used, run, adjusted_p, rule_holds | run = outcome in support/null/contrary and p_raw numeric (not bool) |
| Family table | schema `midigenesis.r6.family_table.v1`, rules_sha256, alpha 0.05, families [{family, m, members, p1_named}], round_level {m, members, threshold 6} | families sorted by name |
| Claim table | schema `midigenesis.r6.claim_table.v1`, rules_sha256, reasons [{id, claim, before, after, entries, p1_named}], unknown_reasons, round_level {count, threshold, met, reasons} | inventory order |
| Table spec | schema `midigenesis.r6.table_spec.v1`, id = file stem, title, entries "all" or ids, columns [{field, heading, places}], numbers | fields from the fixed list; numeric columns need places 0..6 |
| Table row | registry row + folder, outcome (default not_run), reason, n, adjusted_p, interval (sampling weights only), label | |
| Fragment | `<!-- r6:table ID sha256=... lineage=r6:table/ID -->` + content + close marker | sha256 over content |
| Drift report | schema `midigenesis.r6.drift_check.v1`, outcome, items [{kind, line, marker, manuscript, rendered}], coverage {marked, total, ratio}, regions {numbers, tables}, warnings | ratio rounded to 4 places |

Read-only inputs: experiments file, frozen.json, claim-table rules, inventory, result files, multiplicity registry,
manuscript.
