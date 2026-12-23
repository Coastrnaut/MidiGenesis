# Research: MG-4161

- R1 Pairing. Decision: equal-content pairing after id matching, in note-number order. Rationale: id matching stays the
  identity rule (MG-383); only leftovers are paired. Alternative: content matching for all notes (would turn real moves
  into renumbers).
- R2 Release velocity. Decision: field `release_velocity`, 0 = 64 (MG-3955 AC-4). Alternative: raw compare (a MIDI
  round trip would show a false change).
- R3 Settings. Decision: two named keys. Rationale: the other metadata entries are bookkeeping that change on every merge
  or export. Alternative: every key (noisy; would list merge numbers after each merge).
- R4 Merge. Decision: name, not take, chords/sections outside scope; take settings under the tempo/key rule. Rationale:
  taking chords in a whole-song merge needs merge_action.cpp:150 (another agent's file); naming removes the silence.
