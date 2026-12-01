# Data model: MG-430 Large-score indexing

- **IntervalIndex block**: maxEnd (Tick), minPitch, maxPitch (int) per 64 items.
- **NoteLoc**: track (uint32 index into Scene::tracks), index (uint32 into items).
- **Scene**: + noteIndex (unordered_map<StableId, NoteLoc>), + trackIndex (unordered_map<StableId, uint32>).
- **GridCacheKey**: width, height, scrollX, scrollY, rowHeight, zoom.num, zoom.den, background, rowAlt, gridBar,
  gridBeat (Rgba), meterHash (uint64 over ppq and meter changes), hasTimeMap.
- **GridCache**: capacity 16; entries (key, batches, styles) in LRU order; counters hits, misses.
- **Stress fixture**: seed, notes (100,000), tracks (7), bars (160) -> Composition.
