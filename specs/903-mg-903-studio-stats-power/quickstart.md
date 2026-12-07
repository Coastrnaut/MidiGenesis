# Quickstart: `studio stats power` (MG-903)

1. Build: the agent-ninja-release preset through the build token (CLAUDE.md slot rules).
2. `ctest --preset agent-ninja-release -R "^(core\.r7_stats_power|cli\.r7_stats_power|governance\.r6_stats_power|governance\.r6_stats_parity)$"`
   - expected: `r7_stats_power: OK`, `r7_stats_cli power: OK`, `r6_stats_power: OK`, `r6_stats_parity: OK`.
3. Manual: `build/windows-msvc-ninja/Release/midigenesis_studio_core studio stats power --entry E02 --params
   '{"searches": false}' --json` and compare with `python -I scripts/experiments/stats.py E02 --json` (same sizing,
   same freeze verdict).
