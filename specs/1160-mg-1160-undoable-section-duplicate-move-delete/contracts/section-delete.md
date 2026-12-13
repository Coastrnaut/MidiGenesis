# Contract: delete a section

Let the section cover bars s to e-1, and n = e - s.

| Item | Result |
|---|---|
| Section s..e-1 | gone; later sections start n bars earlier |
| Note, chord starting in the bars | gone, also when it sounds past bar e (a notice counts these) |
| Note, chord starting before and sounding into the bars | shortened by the overlap |
| Controller event, key, tempo, metre change in the bars | gone, except the last setting of each kind when later music needs it: then at bar s (order-bound settings: see below) |
| Anything starting at bar e or later | n bars earlier |
| Anything before bar s | unchanged |

Later music needs a setting when the song has material at bar e or later, bar e does not set the same kind at its
start, and the value differs from the one in effect before bar s.

Order-bound settings:

- Bank select (0, 32): the last values before the program that stands at the cut go to one tick before bar s (tick 0 when s is the first
  bar); a bank after the last program goes to bar s, after the program (tick 1 in the first bar).
- Parameter numbers and data (6, 38, 96 to 101): the whole sequence of the bars at bar s, in order, before what bar e sends itself. It is left out
  when the bars before s end with the same sequence.
- Key with s the first bar: the song's own key, no key change.

A notice names a pickup into the deleted section (stays) and one into the next section (goes).

Refusals, song unchanged: `section.last_section` (only one section), `section.bad_policy` (content asked to stay in place),
`section.locked` (locked section, track, note, chord or range would change), `section.meter_varies` (bars of another length follow), and the
existing `section.bad_index`, `section.overlap`, `section.bad_size`, `section.stale_preview`.

Undo label: `Delete section '<label>'`.
