# Quickstart

`ctest --preset agent-ninja-release -R "^backlog\.cap_0220\.ac02_large_file_limit_named$"`

## Results (2026-12-21, slot 1, Release build)

- The test passes. Import time (FR-005, SC-002): 200,000 notes in 16 tracks (1,800,401 bytes) read as a song in **0.44 s**;
  the limit of the test is 60 s.

- Fail check: with the former events message (no numbers) the test fails at "at least 6 events, limit 5 events".
  Restored, it passes.
