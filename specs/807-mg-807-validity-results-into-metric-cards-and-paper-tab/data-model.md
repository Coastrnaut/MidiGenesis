# Data model (MG-807)

- **Card-results file** `results/validity/E-NN.json`: `{schema: "midigenesis.r6.metric_card_results.v1", entry: "E-NN",
  entry_hash: <64 hex>, metrics: [{metric, relations?: {<relation>: "holds"|"fails"}, known_groups?: {verdict:
  "supported"|"not_supported"|"undetermined", estimate?, interval?}, monotonicity?: (same), redundancy?: {cluster,
  partners: [{metric, rho in [-1, 1]}]}}]}`. Rules: metric registered; one source per field across files; E44 cluster label = the cluster's alphabetically first
  metric id, `none` for a metric in no multi-metric cluster; the E44 duplicated-metric control column is never folded.
- **Fold index** `results/validity/index.json`: `{schema: "mg.r6.validity_index/1", files: [{file, sha256, entry,
  source_result, source_result_sha256}], refused: [{entry, reason}], not_run: [entry...]}`.
- **Validity summary** `validity-summary.md`: tables Failing relations, Known-groups/monotonicity not supported or
  undetermined, Redundancy clusters, Untested counts, Effective number (estimate, interval, result file or `not run`);
  each row names its card-results file and source result file.
- States per card field: `untested` (no row) -> verdict with citation (folded). No other transition; a refused entry
  leaves `untested`.
