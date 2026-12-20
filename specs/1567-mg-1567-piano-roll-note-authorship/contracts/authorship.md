# Contract: note authorship (MG-1567)

Qt-free, `midigenesis/pianoroll/authorship.h`:
- `NoteAuthorship noteAuthorship(const std::vector<AuthoredVersion>& oldestFirst, bool truncated = false)`.
- `TrackAuthorship trackAuthorship(const NoteAuthorship&, const Composition& song, StableId track)`.
- `std::string_view authorMark(NoteAuthor)`: "AI" (model), "?" (unknown), "" (person).
- `std::string_view authorWords(NoteAuthor)`: "written by a model" / "written by a person" / "author unknown".
- `std::string trackAuthorshipText(const NoteAuthorship&, const Composition&, StableId track)`:
  "Track <name>: 13 notes by a person, 3 by a model" (zero counts left out; "no notes"); without history:
  "Authorship unknown: the song has no version history".
- `class AuthorshipTracker { NoteAuthorship update(ws::WorkspaceService&, std::string_view branch); }`: reads
  `history` (<= 1000), `revisionMetadata`, `snapshotAt`; model = Agent or provider recorded; person = User; unknown =
  System; target (restore/undo/redo) maps to the restored entry when it is in the list.

Studio: `LayeredRollWidget::setNoteAuthorship(NoteAuthorship)`; note label prefix mark; accessible note description
suffix ", written by ..."; tooltip/description line for the active track.

Acceptance: `backlog.cap_0200.ac01_note_authorship_shown` = `mg_core_tests pianoroll_authorship_check`.
