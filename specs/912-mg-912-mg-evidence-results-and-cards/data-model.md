# Data model: MG-912

| Entity | Fields | Rules |
|---|---|---|
| Registry | schema `mg.r6.results_registry/1`, experiments (path), entries [row], problems [string] | rows in experiments-file order |
| Registry row | id, title, weight, family, claims, moves, status, outcome, estimate, interval, p_raw, mde, reason, of_record, result_sha256, manifest_sha256 | status from STATUS (unknown -> not_run) |
| Results write result | schema, outcome `written`/`written_with_problems`, problems, written [registry.json, registry.md] | |
| Results check result | schema, outcome `ok`/`failed`, failures | Python's order |
| Card-results file | schema `midigenesis.r6.metric_card_results.v1`, entry `E-NN`, entry_hash, metrics (sorted by metric) | indent 1 |
| Validity index | schema `mg.r6.validity_index/1`, files [{file, sha256, entry, source_result, source_result_sha256, source_side, source_side_sha256}], refused [{entry, reason}], not_run, entries | indent 1 |
| Fold result | schema `mg.r6.validity/1`, outcome complete, folded, refused, not_run, counts {failing, redundant, undetermined, untested} | |
| Check result | schema `mg.r6.validity/1`, outcome ok/stale/broken, broken, stale, counts | summary-only: outcome ok/stale, counts, findings |
