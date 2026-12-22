# Tests

- Revision: 601bd12e93 (feat/r7-g046-mgl after `git merge main` at 07aedeb60d), agent-ninja-release.
- Feature regex: `^ai\.(mg2709_plan_grammar|prompt_kit_lessons|prompt_kit_ranges)$|^core\.(prompt_kit|prompt_kit_plan)$` (plus `^governance\.(interface_index|r6_test_honesty|gate_core_step_dropped_list)$`): all pass.
- Final targeted run (src/cli changed, so the whole `^cli\.` suite was included): 540 tests, 537 passed on the first run; the 3 failures (cli.r6_version_json, cli.r6_studio_plan, cli.studio_song_launch) came from binaries not rebuilt after the merge (midigenesis_ws_mcp, mg_qt_tests) and were rerun after rebuilding those two targets (see the group report).
- Interface index MODE=write then check: 0 defects.
