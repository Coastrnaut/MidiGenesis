# Data Model: MG-3335

- LayerChange:
  - layer: metadata, notation, notes, timing, programs or controllers;
  - kind: added, lost or changed;
  - track (string; "" for a file-scope change);
  - channel (0-15, or -1 for meta and SysEx);
  - tick, bar, beat, offset (scope `file` uses bar 0 and beat 0);
  - exact (bool);
  - a and b (event values as JSON arrays, null when absent).
- LayerSummary:
  - heard (bool);
  - count (int);
  - changes (LayerChange list, ordered by tick, track, channel, kind).
- LayerReport:
  - schema `mg.smf.layers/1`;
  - layer_outcome: identical, metadata_only, structure_only or sounding;
  - bytes_identical (bool);
  - layers: metadata, notation, notes, timing, programs and controllers, each a LayerSummary.
