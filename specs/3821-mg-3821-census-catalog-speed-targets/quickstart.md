# Quickstart: MG-3821

1. Build `mg_core_tests` and `mg_qt_tests`.
2. `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^cli\.r6_studio_(script_kill_census(_[234])?|catalog_sufficiency)$"`
3. All five pass. Each prints its counts, "tally: OK" and "time: N s (target M s, a reading)".
4. The gate's own times: `grep -E "kill_census|catalog_sufficiency" <gate run>/test-release.log`.
