# Data model: MG-435 Section range selection

| Field | Rule |
|---|---|
| begin, end | ticks, 0 <= begin < end <= roll::kMaxTick |
| firstBar, endBar | 0-based half-open: firstBar = bar of begin, endBar = bar of (end - 1) + 1 |
| barAligned | begin and end are bar-start ticks |
| tracks | sorted unique scoped track IDs (each is a lane) |
| notes | sorted IDs of valid notes on scoped tracks with begin <= start < end |
| heldOver | valid notes on scoped tracks with start < begin < end() |
| locked | scoped notes (in `notes`) with note lock or track lock |
| sections | keys of sections whose [begin, end) intersects the range, in section order |
| fingerprint | Timeline::fingerprint() of the snapshot used |

## Errors

| Code | Trigger |
|---|---|
| timeline.range_empty | end <= begin, or endBar <= firstBar |
| timeline.range_bounds | negative tick/bar, end beyond kMaxTick, bar index overflow |
| timeline.unknown_track | a scoped track is not a lane (selectX) / all tracks gone (remap) |
| timeline.unknown_section | section index out of range |
| timeline.selection_stale | validateScope with a different song fingerprint |
| timeline.timeline_stale | builders given a Timeline not current for the song |

## Scope text

`"Bars a-b[ (k 'label'[, ...])], <n> track(s), <m> note(s)[ (<l> locked)][, <h> held over]"` with 1-based bars;
when not bar-aligned: `"Ticks t0-t1 (bars a-b), ..."`. Section part lists kind and label of overlapping sections.

## Scope document

`{"kind":"mg.timelineScope","version":1,"fingerprint":...,"ticks":{"begin","end"},"bars":{"first","last"},
"barAligned":bool,"tracks":[...],"notes":[...],"sections":[...],"heldOver":n,"locked":n}` (canonical dump).
