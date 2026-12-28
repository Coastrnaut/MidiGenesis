# Data Model: A take is kept on the track it was played for

In the window's memory only; nothing is stored.

**Take**: notes; start tick; track (number and name when the recording started); song (number shown, title, project file when the recording started).

| State | Keep | Discard |
|---|---|---|
| its track is there and unlocked | one step, the take ends | the take ends |
| its track is locked | refused, the take waits | the take ends |
| its track is gone | refused, the take waits | the take ends |
| another song is shown | refused, the take waits | the take ends |

The armed track plays no part in this table.
