# Quickstart: MG-3016

1. Build `mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^(core\.album_repair_report_(entries|planted)|core\.r6_auto_album_(loop|locality)|cli\.r6_auto_album)$"` - all pass.
3. `studio auto album ... --json` with the mock provider: each `repairs` entry shows `name`, `score_before`, and with a candidate `score_after`, `score_difference`, `kept` ([contract](contracts/album-repair-entry.md)).
