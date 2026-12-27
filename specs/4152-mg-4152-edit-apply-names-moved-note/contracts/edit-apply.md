# Contract: MG-4152 — studio edit apply
- `warnings[]` gains an entry for a `move` op whose notes leave the key at their new place:
  `op <n>: moving puts <count> note(s) out of the key: <pitches>, first at bar <b>, outside <key>; move by scale steps to
  stay in the key, or keep the notes if they are meant`. Exit 0; the notes are written.
- `transpose` warnings are unchanged.
