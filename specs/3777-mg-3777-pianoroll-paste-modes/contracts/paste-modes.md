# Contract: paste modes (MG-3777)

`Result<NoteEdit> pasteEdit(const Composition&, const NoteClipboard&, int bar, const TrackMapping&, const EditScope&, PasteMode)`
- Merge: identical to the MG-422 pasteEdit (EditKind::Create).
- Replace: EditKind::PasteReplace; targets = notes of the target tracks with span.begin <= start < span.end.
- Insert: EditKind::PasteInsert; targets = notes of the target tracks with start >= span.begin; deltaTick = span length.
- Errors: those of the MG-422 pasteEdit.

validateEdit for the new kinds: creations as Create (track exists, in scope, track unlocked, range); targets as Delete
(Replace) or Move by deltaTick (Insert): scope, note_missing, note_track_mismatch, track_locked, note_locked,
edit_out_of_range; edit_empty only when there are no creations. applyEdit: removes/moves the targets, then adds the
creations; all or nothing.

Label: "Paste (replace) N notes in K tracks, R removed" / "Paste (insert) N notes in K tracks, M moved later".

GUI: Ctrl+Alt+V cycles merge -> replace -> insert -> merge; status "Paste mode: replace."; accessible description
"paste <mapping>, <mode>"; Ctrl+V / Ctrl+Shift+V paste in the current mode.
