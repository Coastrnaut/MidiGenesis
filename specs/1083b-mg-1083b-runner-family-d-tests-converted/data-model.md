# Data model: MG-1083b

- **Assertion map row**: id (DP-nnn, DR-nnn, UM-nnn), old file:line, old check text, new check, subject old -> new,
  expected source (hand / fixture expect).
- **Planted deviation fixture** (tests/r6/runner/planted_deviations/*.json, unchanged): manifest, result, attempts,
  declared, entry, analysis_committed_utc, expect [[class, severity]...].
- **Evidence record** (MG-721 runner-refusal.json): {test, failures[], runs{min_clusters, inside_<method>, unlisted,
  clusters_<n>}}.
