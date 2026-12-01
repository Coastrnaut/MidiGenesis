# Data model: MG-433 Section markers

| Entity | Fields | Rules |
|---|---|---|
| SectionMarker | section, key, kind, label, type, firstBar (0-based), bars, begin, end, beginMicros, endMicros, meter (num/den at start), microsPerQuarter at start, tempoChangesInside, meterChangesInside, locked, description | begin/end from MG-432; micros = exactMicros(tm, tick); "inside" = begin < tick < end (a change at begin belongs to this section, at end to the next) |
| MarkerHit | section, key, begin, end | from `markerAt` |
| TimelineLayout | width, height, headerWidth, markerRowHeight, laneHeight, minimapHeight | canvas x = widget x - headerWidth; marker row y = minimapHeight .. + markerRowHeight |

## Kind table (case-insensitive exact words)

| Kind | Words |
|---|---|
| intro | intro, introduction |
| build | build, buildup, build-up, riser, prechorus, pre-chorus |
| theme | theme, verse, chorus, hook, a, b |
| break | break, breakdown, bridge, interlude |
| climax | climax, drop, peak |
| outro | outro, ending, coda |
| custom | anything else, including empty |

## Rectangles and hits

x0 = vp.xOfTick(begin); x1 = max(x0 + 1, vp.xOfTick(end)); pixel x hits iff x0 <= x < x1. Hits pick the marker with
the largest (begin, index). Draw order = ascending (begin, index).

## Description text

`"<Kind> '<label>' (<type>), bars <first+1>-<first+bars> (<bars> bar[s]), starts <m:ss.mmm>, lasts <m:ss.mmm>"`
plus `", locked"` when locked; `m:ss.mmm` from integer microseconds (floor to milliseconds).

## Errors

| Code | Trigger |
|---|---|
| timeline.time_overflow | a checked product or sum exceeds 63 bits |
| timeline.tick_range | exactMicros with a negative tick |
