# Quickstart: validate MG-894

Prerequisite: Release build of the slot (`cmake --build --preset agent-ninja-release` through the build token).

1. `ctest --preset agent-ninja-release -R "^(core\.r6_energy_velocity_monotone|cli\.r6_energy_velocity_export|core\.r6_energy_response)$"`
   Expected: all pass; the core check prints the 11 grid means (strictly increasing), the ramp first/last bar means and
   `r6_energy_velocity_monotone_check: OK`.
2. Manual: write tests/fixtures/mgl/energy/grid.mgl with ENERGY 0.2 and 0.4, run
   `midigenesis mgl compile PLAN --out a.mid` for each and compare: the files differ in velocities only.
3. Full Release ctest: every changed pin or golden is listed in implementation-notes.md.

Fixtures are hand-built (tests/fixtures/mgl/energy/); never the R6-004 songs, E03 output or out/r6-holdout.
