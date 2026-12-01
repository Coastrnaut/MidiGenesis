# Data model: MG-432 Timeline hierarchy

All values are derived from one `Composition` snapshot; none is stored.

| Entity | Fields | Rules |
|---|---|---|
| SectionEntry | index, key, label, type, startBar, bars, begin, end, locked, source, overlaps | begin = barToTick(startBar), end = barToTick(startBar + bars); key = "sec1/<index>/<startBar>/<label>"; source Plan iff plan section i has name == label and bars == bars; overlaps iff another section's [begin,end) intersects |
| Region | kind (Section, Gap), section (index or kNoSection), begin, end, firstBar, endBar | Regions are sorted, contiguous from tick 0 to the bar-rounded end, non-empty, non-overlapping |
| Clip | trackId, region, begin, end, noteCount, lockedNotes, firstStart, lastEnd | One per (track, region) with noteCount >= 1; begin/end = region bounds; lockedNotes counts note lock or track lock |
| TrackLane | trackId, name, role, muted, solo, locked, noteCount, clips | Song order; clips ascending by region |
| Timeline | sections, regions, lanes, endTick, endBar, planStatus, fingerprint, rejected, timeMap | endTick = bar-rounded max(valid note end, section end); rejected = skipped notes |

## Region construction

1. Sort section indices by (begin, index). cursor = 0.
2. For each: if begin > cursor add Gap [cursor, begin); if end > max(cursor, begin) add Section region
   [max(cursor, begin), end); cursor = max(cursor, end).
3. If endTick > cursor add Gap [cursor, endTick).

## Errors

| Code | Trigger |
|---|---|
| timeline.duplicate_track_id | two tracks share an ID |
| timeline.section_range | section with bars <= 0, startBar < 0, or end beyond `roll::kMaxTick` / bar index overflow |
| timeline.too_many_notes | more than maxNotes valid notes |

Notes with duration <= 0, pitch outside 0..127, start < 0 or end > `roll::kMaxTick` are skipped and counted.

## Plan status

| Status | Condition |
|---|---|
| None | no `mgl.plan` metadata |
| Unloadable | stored plan does not parse |
| Matched | same section count and every index matches |
| Detached | otherwise |
