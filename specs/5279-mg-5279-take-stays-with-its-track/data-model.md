# Data Model: A take is kept on the track it was played for

In the window's memory only; nothing is stored.

**Take**: notes; start tick; track (number, name and mark when the recording started, or when the person gave the take to it); song (number shown, title, project file when the recording started).

| State | Keep | Discard |
|---|---|---|
| its track is there and unlocked | one step, the take ends | the take ends |
| its track is locked | refused, the take waits | the take ends |
| its track is gone, or can't be told for certain | refused, the take waits; "Use the armed track" makes the armed track its own | the take ends |
| another song is shown | refused, the take waits; "Use the armed track" as above | the take ends |

The armed track plays no part in this table except by that button.

**Mark of a track**: a number for one track in this session. Edits keep it; a version seen before brings its marks back; otherwise new.
