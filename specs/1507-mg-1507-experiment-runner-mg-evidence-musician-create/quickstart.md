# Quickstart: MG-1507

Deferred to the final test run.

1. `ctest --preset agent-ninja-release -R "^test_mutation_(catalog|meter_key|recorded_songs)$|^test_(mcp_evolution|staged_campaign)$"`: all pass. `recorded_songs`
   fails until its ten hashes are recorded at `c1d3f0447` (command in the header of the file).
2. Read `docs/lab/reference/evolution/mutation-catalog.md`: it states the beat rule and the key rule, and no longer lists
   the two old limits.
