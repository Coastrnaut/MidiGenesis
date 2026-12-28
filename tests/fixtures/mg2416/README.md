# MG-2416 stored motif search report

What this is: a motif search report made before MG-2416, and the plan it was made from.

- `motif-plan.mgl`: a made-up four-bar song. The lead states a four-note figure; the pad plays a chord of 20 different
  pitches in bar 2, four more than the search's 8 top and 8 bottom voices.
- `motif-report-mg687.json`: the `report` block printed by `midigenesis_studio_core studio lab detect --detector motif
  --motif-track MEL --motif-bar 1 --motif-bars 1` for that song (`midigenesis mgl compile --seed 1`), from the binaries of
  revision c3c9a59fe9 (2026-12-23), one day before MG-2416 was written. It has no `limits` block.

Tests: `backlog.r8_143.ac02` reads the report and writes it back byte for byte; `cli.localize_change_mg2416` compiles the
plan with today's program and expects the same report. Do not regenerate the report from a newer build.
