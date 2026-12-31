# Data Model: MG-3017 (computed, never stored)

## LockCheck
| Field | Rule |
|---|---|
| subject | track \| note \| chord \| section |
| identity | track id, note id, chord start tick, section start bar |
| state | identical \| changed \| removed |
| notes_changed, controls_changed | counts (tracks; controls_changed = the larger of the unmatched events on either side); 0 otherwise except notes_changed for sections |

| settings_changed | tracks only: locked, muted, solo, group, name, program, channel, other (engine, role, source), in this order |

Beside the list: `region_locks_not_checked`, a number or null.

Order: subject (track, note, chord, section), then identity ascending.

## What counts as a changed note
A note id on one side only, or on both sides with another track or another content; the lock mark doesn't count, and release velocity 0 equals
64. A removed and an added note of one track with equal start, duration, pitch, velocity, release velocity and articulation are paired first
and count as no change.

## RequestCheck (only with a request)
| Field | Rule |
|---|---|
| tracks, bars | as given (bars 1-based inclusive) |
| changed_inside | changed notes in scope + differing controller events of requested tracks in range |
| took_effect | changed_inside >= 1 |
| changed_outside | count of changed notes out of scope + differing controller events outside |
| outside | up to 20 {track, bar} ascending, then "more" count |
| other_changes | names in this order: tempo, metre, key, chords, sections, tracks |
