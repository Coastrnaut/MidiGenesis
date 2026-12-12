# Data Model: percussion part

## Percussion instrument (per part)
- `key` (MIDI note number), `id` ("P<n>-I<key>"), `name` (General MIDI percussion name or "Drum <key>"),
  `step`, `octave`, `notehead` (normal, x, circle-x, diamond).
- One per distinct key used by the track, in increasing key order.

## Report
- No `percussion_track` item; `velocities` per part applies to percussion parts too (MG-1266).
