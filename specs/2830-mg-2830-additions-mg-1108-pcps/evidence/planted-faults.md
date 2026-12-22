# MG-2830 planted faults

## 1. Last pitched track dropped

- Fault: keyReportJson (src/evolution/lab_commands.cpp) dropped the last pitched track (BASS) from `tracks`, keeping the denominator.
- Build: midigenesis_ws (agent-ninja-release), rc 0. Run with the other features' faults in one build (independent tests).
- Result: cli.mg2830_p001_fsharp_joined failed with 8 findings, among them "A1: tracks add up to 1030720 ticks, denominator says 1453120", "A1: pc_histogram[2] 0.433385 is not 376320/1453120" and "A1: 3 pitched tracks, fixture 4" (the same for A2).
- Restored with `git checkout -- src/evolution/lab_commands.cpp`; `grep PLANTED` in that file is 0; rebuilt before the final runs.

## 2. Drum notes counted in the denominator

- Fault: keyReportJson added the note ticks of the drum and percussion tracks to `total_ticks` (the tracks stay excluded from the list).
- P001 has no drum track, so the test also runs P005 (house, one drum track) on arm A1 with seed 2026 and checks that the drum track is named in `excluded_tracks`, that no listed track is drums or percussion, and that the listed tracks add up to the denominator.
- Build: midigenesis_ws, rc 0. Result: cli.mg2830_p001_fsharp_joined failed: "P005: tracks add up to 1137920 ticks, denominator says 1217000".
- Restored with `git checkout -- src/evolution/lab_commands.cpp` (`grep -c PLANTED` 0); rebuilt before the final runs.
