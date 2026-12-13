# Contract: time axis

| Function | Result |
| --- | --- |
| place of a tick (tempo map) | units in time; 0 for the start |
| tick at a place (tempo map) | the last tick whose place is at or before it, so the place of a bar line gives that bar |
| time copy of a read model | same sections, regions, lanes and clips with places in time |
| time copy of the notes | the same notes with starts and ends in time, for the density drawing |

View: `setAxis(Beats | Time)`; the view's own bar and section choices always answer in the original song's bars and ticks.
Panel: list "Axis" with "Beats" and "Time", object name `timelineCompareAxis`; the panel's text ends with "Axis: beats." or
"Axis: time (seconds from the start)."

Test: `gui.timeline_compare.beat_and_time_views`.
