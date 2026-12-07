# Quickstart: MG-898

From the slot root, through the build token wrapper (CLAUDE.md):

1. Build: `cmake --build --preset agent-ninja-release -j 8`.
2. Run: `ctest --preset agent-ninja-release -R "^(core\.r7_stats_portable_math|core\.r7_stats_python_rng|core\.r7_stats_draw_order|governance\.r7_stats_no_std_distributions|cli\.r7_stats_describe|governance\.r6_stats_parity)$" --timeout 900`
   Expected: all pass; the core programs print `... : OK (N values)`.
3. Regenerate pins (only when the oracle changes): `python -I tests/r6/stats/r7/make_pins.py --write`; then the
   governance parity test must still pass.
4. `midigenesis_studio_core studio stats describe --json` prints the constants of [contracts/stats-describe.md](contracts/stats-describe.md).
