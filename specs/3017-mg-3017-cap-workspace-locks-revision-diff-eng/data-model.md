# Data Model: MG-3017 (computed, never stored)

## LockCheck
| Field | Rule |
|---|---|
| subject | track \| note \| chord \| section |
| identity | track id, note id, chord start tick, section start bar |
| state | identical \| changed \| removed |
| notes_changed, controls_changed | counts (tracks; controls_changed = the larger of the unmatched events on either side); 0 otherwise except notes_changed for sections |

Order: subject (track, note, chord, section), then identity ascending.

## RequestCheck (only with a request)
| Field | Rule |
|---|---|
| tracks, bars | as given (bars 1-based inclusive) |
| changed_inside | changed notes in scope + differing controller events of requested tracks in range |
| took_effect | changed_inside >= 1 |
| changed_outside | count of changed notes out of scope + differing controller events outside |
| outside | up to 20 {track, bar} ascending, then "more" count |
