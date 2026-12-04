# Data Model: RP-170

- **Commit**: sha, parents, date, subject, body, round (from max MG id in message: <=MG-301 R1-2, 302-581 R3, 582-611 R4, >=612 R5, none -> inherit nearest), files[] (path, status, added, deleted).
- **FixtureClass**: enum {fixtures_dir, oracle_json, sha256, regression_library, corpus_json, hash_only_test}; first match wins in that order.
- **RepinEvent**: sha, path, class, lines (added+deleted), kind {co_changed, separate}, triggers[] (subsystems), post_failed_gate (bool).
- **Branch**: merge sha, commit shas, has_separate_repin (bool).
- Validation: only status M counts; merges excluded; output keys sorted; lists sorted by (count desc, path).
