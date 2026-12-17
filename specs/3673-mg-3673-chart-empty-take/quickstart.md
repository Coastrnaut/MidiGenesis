# Quickstart: MG-3673

1. Build: `cmake --build --preset agent-ninja-release --target midigenesis mg_core_tests` (through the build token).
2. Core check: `ctest --preset agent-ninja-release -R "core\.chart_empty_take|mcp\.chart_write|core\.chart_protection|core\.chart_format3|core\.chart_lossless"`. Expected: all pass, and `chart_empty_take_check: OK`.
3. CLI: `ctest ... -R cli\.chart_empty_take`. It writes a synthetic CHART 3 chart, extracts section 1 of BASS in preserve mode, writes it with `--empty`, and checks the `TAKE BASS preserve empty` line and the `emptied` list.
