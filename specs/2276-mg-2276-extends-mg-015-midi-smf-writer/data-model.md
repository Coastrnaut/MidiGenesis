# Data model: MG-2276

## LengthReport ("length" in export_report.json)

| Field | Type | Meaning |
|---|---|---|
| arrangedBars | int | the song's bar count |
| arrangedEndTick | int | start tick of the bar after the last arranged bar |
| arrangedFrom | "sections" or "notes" | where the arranged length came from |
| soundedStartTick / soundedStartBar | int or null | first note-on of full_composition.mid; bar 1-based |
| soundedEndTick / soundedEndBar | int or null | last note-off; bar is the one that holds tick end-1 |
| endOfTrackTick | int | latest end-of-track mark of the file's tracks |
| silentLeadTicks | int or null | soundedStartTick |
| silentTailTicks | int or null | max(0, arrangedEndTick - soundedEndTick) |
| overrunTicks | int or null | max(0, soundedEndTick - arrangedEndTick) |

## StreamChange

| Field | Type | Meaning |
|---|---|---|
| track | int | 0-based track number in the file (0 = conductor) |
| name | string | the track name meta event (empty when none) |
| change | "changed", "added", "removed" | |

Validation: identical streams are not listed; the list is in track order.
