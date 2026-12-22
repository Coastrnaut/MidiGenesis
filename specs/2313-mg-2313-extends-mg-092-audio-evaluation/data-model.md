# Data model: MG-2313

- **TrackRenderLine**: `track` (StableId), `name`, `status` ("ok" | "silent" | "clipped" | "muted"), `peakDbfs`,
  `rmsDbfs`, `clippedSamples` (0 for muted).
- **AbSide**: `label` (non-empty, the two differ), `gainDb` (<= 0), `rmsBeforeDbfs`, `rmsAfterDbfs`, `audio`.
- **LabelledAB**: `a`, `b` (AbSide), `matchedRmsDbfs`, `text` (FR-006 wording plus one line per side).
- Errors: `ab.silent` (names the side), `ab.bad_label`, `ab.format_mismatch`; render errors pass through.
