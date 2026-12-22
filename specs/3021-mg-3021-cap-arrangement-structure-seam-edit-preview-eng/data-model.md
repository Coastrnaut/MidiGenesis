# Data model: MG-3021

- **SeamPreviewOptions**: seam (int, 1 ≤ seam < sections), windowBars (1..4, default 1).
- **TakeKind**: untouched | tension | texture | combined (this order).
- **TrackChange**: track id, name, pitch, length, velocity, onset, added, removed (counts), locked (bool),
  arrivalRoot (pitch class, tension and combined only, -1 otherwise), approachPitch (-1 when unchanged).
- **Take**: kind, song (Composition), per-track changes, totals.
- **SeamPreview**: seam, fromSection, toSection (labels), seamTick, windowStart, auditionStart, auditionEnd,
  arrivalRoot, takes[4].
- **Check finding**: `take <kind>: <rule>` with rule in {order, untouched, settings, outside_window, tension_dimension,
  texture_dimension, velocity_lowered, combined, audition_window}.
- Validation: auditionStart = max(0, barToTick(bar(windowStart) − 1)); auditionEnd = min(endTick, barToTick(bar(seam) + 1)).
