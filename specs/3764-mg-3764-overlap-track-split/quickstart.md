# Quickstart: MG-3764

- `ctest -R "^cli\.mgl_decompile_overlap$"`: generates funk seed 7 (40 bars) as a project, decompiles it: no
  `_overlap` track and an overlap_trimmed warning; with `--overlap-lanes` the `_overlap` tracks are back and named.
- `ctest -R "^mgl\.r6_decompile_overlap_lossless$"`: the planted two-note track (C4 0..960, C4 480..1440) gives one
  track with 480 and 960 ticks; a same-start pair keeps one note; the default library call still splits.
