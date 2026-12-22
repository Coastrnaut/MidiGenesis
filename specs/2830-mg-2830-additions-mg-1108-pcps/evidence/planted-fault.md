# MG-2830 planted fault

- Fault: keyReportJson (src/evolution/lab_commands.cpp) dropped the last pitched track (BASS) from `tracks`, keeping the denominator.
- Build: midigenesis_ws (agent-ninja-release), rc 0. Run with the other features' faults in one build (independent tests).
- Result: cli.mg2830_p001_fsharp_joined failed with 8 findings, among them "A1: tracks add up to 1030720 ticks, denominator says 1453120", "A1: pc_histogram[2] 0.433385 is not 376320/1453120" and "A1: 3 pitched tracks, fixture 4" (the same for A2).
- Restored with `git checkout -- src/evolution/lab_commands.cpp`; `grep PLANTED` in that file is 0; rebuilt before the final runs.
- Not planted separately: drums counted in the denominator. The per-track sum check and the fixture's total catch it the same way (the total would rise above the per-track sum).
