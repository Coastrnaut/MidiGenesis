# Data model: MG-425 Scale and chord guides

Read-only over the song (key, keyChanges, chords, timeMap); no persistence.

- **GuideSettings**: `scale` (bool), `chord` (bool); the roll starts with both false.
- **GuideRegion**: `kind` (Scale | Chord), `start` < `end` (ticks), `pitchClasses` (sorted, distinct, 0..11), `emphasis` (tonic or root pitch class, -1 none), `label`, `known` (false for an unknown scale name).
- Scale regions: initial key from tick 0, then each key change from `barToTick(bar)`; ordered, non-overlapping, contiguous.
- Chord regions: each chord with duration > 0 over [start, min(start + duration, next chord start)); pitch classes = stored classes plus root.
- Guide drawing: Background-layer batches after the background rows (Dots for scale, Diagonal for chords, Thick outline for emphasis), Label-layer texts at region starts.
