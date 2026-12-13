# Quickstart: lead engines follow chords

```bash
ctest --preset windows-msvc-release -R "^backlog\.cap_0180\.ac05_every_lead_engine_follows_chords$"
```

Expected `lead_chord_follow_check: OK` plus a line `plain mode: N of M lead engines ignore chords` (informational).
Written and compiled; runs in the owner's final test run.
