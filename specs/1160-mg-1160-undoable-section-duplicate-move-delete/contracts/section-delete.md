# Contract: delete a section

Let the section cover bars s to e-1, and n = e - s.

| Item | Result |
|---|---|
| Section s..e-1 | gone; later sections start n bars earlier |
| Note, chord starting in the bars | gone, also when it sounds past bar e (a notice counts these) |
| Note, chord starting before and sounding into the bars | shortened by the overlap |
| Controller event, key, tempo, metre change in the bars | gone, except the last setting of each kind when later music needs it: then at bar s |
| Anything starting at bar e or later | n bars earlier |
| Anything before bar s | unchanged |

Later music needs a setting when the track (for tempo, metre and key: the song) has material at bar e or later, bar e does not set the same kind at its
start, and the value differs from the one in effect before bar s.

Refusals, song unchanged: `section.last_section` (only one section), `section.bad_policy` (content asked to stay in place),
`section.locked` (locked section, track, note, chord or range would change), `section.meter_varies` (bars of another length follow), and the
existing `section.bad_index`, `section.overlap`, `section.bad_size`, `section.stale_preview`.

Undo label: `Delete section '<label>'`.
