# Data Model: MG-3764

- **DecompileOptions**: `overlapLanes` (bool, default true = MG-665 split).
- **Resolved note**: start unchanged; duration = min(duration, next same-pitch start - start) when that start is later;
  left out when the next same-pitch note starts on the same tick.
- **Report kinds**: `mgl.decompile.overlap_trimmed` (warning, count of shortened notes, first score path) and
  `mgl.decompile.overlap_merged` (warning, count of left-out notes, first score path); hint
  "use --overlap-lanes to keep them on separate <track>_overlap tracks".
