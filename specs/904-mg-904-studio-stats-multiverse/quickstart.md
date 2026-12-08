# Quickstart: `studio stats multiverse` (MG-904)

1. Build through the build token (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^(core\.r7_stats_multiverse|cli\.r7_stats_multiverse|governance\.r6_stats_parity)$"`
   - expected `r7_stats_multiverse: OK`, `r7_stats_cli multiverse: OK`, `r6_stats_parity: OK`.
3. Manual: write the robust planted case of tests/r6/stats/multiverse_reference.json to raw.json and a declaration with
   its sha256, run `studio stats multiverse --declaration decl.json --raw raw.json --params '{"frozen_estimate": 2.75}'
   --json`; label robust, same_sign_share 1.0, n 144; `svg` equals `stats.curve_svg(stats.specification_curve(...))`.
