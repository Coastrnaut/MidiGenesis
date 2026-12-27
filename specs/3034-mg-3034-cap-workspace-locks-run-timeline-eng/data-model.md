# Data Model: MG-3034 (computed, never stored)

## TimelineEntry
| Field | Rule |
|---|---|
| position | 1-based run position among all windows |
| stage | foundation \| rhythm \| orchestration |
| section, track, fromBar, toBar, key | from the window |
| mark | rejected \| stopped |
| kind | windowClass |
| errorCode | the window's error code |

## Cascade (optional)
| Field | Rule |
|---|---|
| entry | the first entry of the not-accepted suffix |
| chain | suffix length (>= 2) |
| after | chain - 1 |

## RunTimeline
entries (run order), rejected and stopped counts, optional cascade.
