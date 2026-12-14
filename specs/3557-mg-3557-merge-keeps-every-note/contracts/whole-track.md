# Contract: a track that one version removed and the other one changed

Replaces the line "track removed in i, c unchanged since b" of `specs/384-*/contracts/selective-merge.md`.

| Case (b = base, c = current, i = incoming) | Result of preparing the merge |
|---|---|
| i removed the track, c has it unchanged | removed, no question (as before) |
| c removed the track, i has it unchanged | stays away, no question (as before) |
| i removed it, c changed the track or any note of it | one conflict `track:<id>`; the track stays complete so far |
| c removed it, i changed the track or a note of it in the merged bars | one conflict `track:<id>`; the track stays away so far |

| Answer | Track is in the chosen version | Track is not in the chosen version |
|---|---|---|
| keep current, take incoming, take base | the track with all notes of that version | no track |
| manual, with a value | the typed track with the notes of the version that has it (current first, then incoming) | |
| manual, empty | | no track |

- No conflict `note:<id>` for a note that is in this track in the current or the incoming version.
- No conflict either for a note that the changing version moved from this track to another one. It is in that other track with every
  answer. "Take base" also gives the old track its note back, as a note with a new number.
- When the track goes because the incoming version removed it, the notes that the incoming version had moved to other tracks are put
  there. A target track that is not in the result is left out.
- `renumbered` names the old and new numbers of notes whose number was in use.
- The texts of base, current and incoming end with the number of notes, for example `'Bass', channel 1, program 33, 8 notes`.
- Amendment 001: answers about single notes are applied first, then all whole tracks. If a note's answer puts it into a whole track, the
  track brings it; if the answer for that track does not have the same note: `ws.merge.resolution`, and nothing changes.
- Reason `locked`: the removal would change locked music. `take_incoming` and `manual` are not offered; `take_base` only if it changes
  nothing that is locked. The same check leaves out `take_base` for a single item whose old place is locked now.
- Amendment 002: `manual` is offered whenever `take_incoming` is; a typed value that changes locked music gives `ws.merge.locked`.
- Amendment 002: a copy of a note with a new number is only in a whole track that an answer brought, and only when the note itself is in
  another track because a version moved it there.
