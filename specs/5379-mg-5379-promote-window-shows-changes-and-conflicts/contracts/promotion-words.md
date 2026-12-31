# Contract: the text above the choice (MG-5379)

```text
Notes that the candidate changes: N
PART: PLACE, length L -> PLACE, length L (changed: FIELDS)      one line for each note, in the order of the song
PART to PART: ...                                                the note goes to another part
PART: new note, PLACE, length L
PART: removed note, PLACE, length L
Other changes (chords, sections, parts, locks or settings): N    only when N > 0
                                                                 empty line
This list may be incomplete: an older program version took       only after such a merge, then an empty line
only a part of this draft and didn't record what it left out.    (one line in the window)
The promotion can take that too.
No conflicts with branch B.
Conflicts with branch B: N
ITEM: REASON                                                     one line for each conflict of the preparation, in its order
The conflicts with branch B could not be checked (CODE).
```

- The changes are those between the last version that candidate and branch share and the candidate (`previewWholeDraft`).
- PLACE: `bar 3, beat 1.25`, by the metre of that side's version, at most two decimals. L: `0.5 quarter notes`, `1 quarter note`.
- ITEM: `Note in PART, PLACE`, `Chord at PLACE`, `Section at bar N`, `Part NAME`, `Rule of the song ID`, `Plan`. A note's place is the
  branch's; when it is gone there, the candidate's.
- REASON: the sentence of Merge from branch for the same reason.

Window `promoteDialog`: `promoteAbout` (the candidate; after a change of the branch also "Branch B changed since this list was made. This is
the new list.", or after the person's own edits "Your own unsaved changes were saved first, so branch B has a new version. This is the new list."), `promoteChanges` (the text above, read-only), buttons `promoteAsAlternative`, `promoteIntoBranch` and Cancel (default).
