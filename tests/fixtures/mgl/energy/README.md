# Section ENERGY velocity fixtures (MG-894)

What this is: hand-built plans for the section energy velocity tests.
How to run it: nothing to run here; the energy velocity tests read them (run with `ctest --preset
windows-msvc-release`).

Hand-built MGL plans written for MG-894 (no copied music; not the R6-004 songs, E03 output or the sealed holdout).
`@ENERGY@` is replaced by the check program with nothing (no section ENERGY) or `; ENERGY a` / `; ENERGY a TO b`.

- `grid.mgl.in`: one 4-bar section, C major, 100 BPM, 4/4, C | Am | F | G; lead `contour_arch`, bass `bass_octave`,
  drums `drums_rock` at `PARAM velocity = 0.8` (MG-653 loudness option, so its accents stay below 127 at energy 1). Used for the ENERGY grid 0.0..1.0 (core.r6_energy_velocity_monotone, cli.r6_energy_velocity_export).
- `ramp.mgl.in`: the same section with a lead playing a THEME of identical quarter notes (C5), so only the energy factor
  moves the velocity. Used for the rising and falling ramp checks.
