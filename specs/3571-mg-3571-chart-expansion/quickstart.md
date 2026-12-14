# Quickstart: MG Chart expansion

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_mgl chart_expand_check` (through the build token).
2. In the one full test run, `ctest -R core.chart_expand` expects `chart_expand_check: OK`: both fixtures rebuild to
   the SHA-256 in `tests/fixtures/chart/expected.tsv`, swing cases land on the expected ticks, the score note count
   equals the file's note-ons.
3. The 400-song check is `studio chart parity <manifest>` (MG-3572/3574).
