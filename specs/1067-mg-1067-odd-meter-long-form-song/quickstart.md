# Quickstart: MG-1067

Build (token), then `ctest --preset agent-ninja-release -R "^core\.song_from_source(_meter)?$"` (test token).
Expected `song_from_source_meter_check: OK` and `song_from_source_check: OK`.
