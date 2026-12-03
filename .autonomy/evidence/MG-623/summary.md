# MG-623 evidence summary (agent, slot-2)

Source: 74341560 (feat/mg-623-song-metrics, built on feat/mg-617-whole-melody-metrics).
Host: shared build PC with other slots building; timings are indicative only.

- red-phase.txt: core.song_metrics and oracle.song_fit failing against API stubs (before implementation).
- baseline-fitpy.txt, baseline-probe.txt: fit.py on the eight lab songs (seed 1) and the 160-bar probe before the feature
  (probe .mid: arrangement.section_contrast unknown, confidence 0).
- green-targeted.txt: core.song_metrics (known answers; 160-bar song family computed in well under 1 ms) and
  oracle.song_fit: 120 values compared with fit.py, worst delta 0.0005 (fit.py rounds to 3 decimals), tolerance 0.02;
  probe .mid song.section_contrast 0.198 with confidence 1.000 over 19 pairs of 8-bar blocks.
- core-release-targeted.txt: windows-msvc-core-release, 56/56 (song|metric|oracle|mcp|analysis|calibration).
- release-full.txt: windows-msvc-release full suite minus benchmarks, 1040/1042; the two failures (ux.capability_map,
  ux.capability_map_negative) are pre-existing orphans from MG-624's refused-plan dialog controls (src/gui), outside
  this feature (the orphaned controls are in src/gui files this branch does not touch; not re-run on a pre-feature tree).
- fixture-hashes.txt: changed generated docs and MCP interop expected files with old/new SHA-256.
- Not done: no listening, no provider calls, no calibration; values are descriptors and guards, not quality.
