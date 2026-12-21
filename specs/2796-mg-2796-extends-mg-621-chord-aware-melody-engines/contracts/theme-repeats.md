# Contract: theme repeats under sound rules 2

Applies to a cell when all hold: it plays a THEME or PHRASE without an engine; the track is not drums or percussion and
not on channel 10; the track has no `FOLLOW HARMONY`; the section has a harmony; the theme does not fit its loop; the
cell has a second statement.

Then each repeat note on a strong beat (beat 1, and beat 3 when the metre has four beats) that is not in the sounding
chord moves to the nearest chord note (ties as in MG-620). When a pitch changed: mark, one note
`mgl.compile.sound_rules` for the track and section, and "repeats fitted to the harmony" in the motif use of each changed
statement. `mgl lint` judges the same pitches.
