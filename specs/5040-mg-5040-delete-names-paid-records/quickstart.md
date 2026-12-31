# Quickstart: MG-5040

Build the target `mg_studio_tests` and the two test programs, then run offscreen:

```text
ctest --preset agent-ninja-release -R "^(test_transcript_controls|test_mg4207_session_record)$" -j 8 --timeout 900
```

Expected: both pass. `recordsOutsideTheSongAreNamed` covers the four combinations and the unchanged files; `recordsWithoutTextAreToldAndDeleted` covers the real window.

Plants: `5040-P1` (today's window: nothing named), `5040-P2` (the answers are deleted with the records), `5040-P3` (an empty folder is named), `5040-P4` (the question says nothing). Each must turn a test red.
