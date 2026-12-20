# Contract: finding note pair and note menu (MG-1565)

`Result<std::vector<NoteTarget>> findingNotePair(const Composition&, const theory::Finding&)`
- Exactly two entries, in the finding's track order, on success.
- Per track: note with start == tick (lowest pitch, then id); else note with start < tick < end (same ties).
- Refusals (no change): `pianoroll.finding_not_pair` (tracks.size() != 2 or both the same track),
  `pianoroll.finding_track_missing` (index out of range), `pianoroll.finding_note_missing` (no note at the tick).
  Messages name "bar B beat b".

`std::string describeFinding(const theory::Finding&)` -> "<rule id>, bar B beat b: <voice> and <voice>".

GUI: Enter on a findings row -> selection = pair, cursor = first; Shift+F10 / Menu -> note menu at the cursor note;
menu top-left = cursor note rect top-left clamped into the roll; menu close -> roll focus, same cursor. No note under the cursor -> status "No note under the cursor", no menu.

GUI refusal `pianoroll.finding_out_of_scope` when either note is not selectable in the edit scope (the roll selects
only editable notes); the message names the tracks to include in a multi-track edit. Selection unchanged.
