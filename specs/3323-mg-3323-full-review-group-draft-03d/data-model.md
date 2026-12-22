# Data model: MG-3323

## ReturnEntry
| field | rule |
|---|---|
| name | theme name; "hook" for the declared hook |
| kind | "theme" or "hook" |
| found | a place starts in a bar after the last bar of the first place (earliest start; ties: lower track) |
| bars | 1-based bars covered by the later places, unique, ascending (empty when not found) |
| searched | section types of the song, once each, in song order (empty without sections) |
| summary | `found in bars 17-18[, ...]`, `not found; searched verse, chorus`, `not found; searched the whole song`, or `not checked: <reason>` |

Order: recorded themes, then the hook (only when its state is measured).
