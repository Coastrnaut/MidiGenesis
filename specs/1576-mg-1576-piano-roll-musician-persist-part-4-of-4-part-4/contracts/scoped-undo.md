# Contract: scoped undo (MG-1576)

`bool touchesScope(const Composition& before, const Composition& after, const UndoScope&)` - the step changed a note or
(whole-track scope) a setting in the scope.
`Result<ScopedUndoResult> scopedUndo(const Composition& before, const Composition& after, const Composition& current,
const UndoScope&, const std::string& stepLabel)`.
Errors: pianoroll.undo_bad_scope (no tracks, bad bar range), pianoroll.undo_track_missing (a scope track missing in
before, after or current), pianoroll.undo_nothing_in_scope, pianoroll.undo_conflict, pianoroll.track_locked,
pianoroll.note_locked. On error nothing is produced; `current` is never changed (const).
Label: "Undo <stepLabel> in <track names>[, bars a-b]".

UndoHistory: `std::size_t cursor() const`, `const Composition* stateAt(std::size_t) const`,
`std::string labelAt(std::size_t) const` (read-only).
StudioDocument: `bool undoScoped(const roll::UndoScope&, QString* message)` - legacy history only; finds the latest step
k (1..cursor) with touchesScope(state k-1, state k); applies the result as one step; message = label or refusal.
Errors added: doc.ws.scoped_undo_unsupported (attached).
Roll: Ctrl+Alt+Z - scope = active track, bars = the selected notes' bar span when notes are selected on it; status text
shows the label or the refusal.
