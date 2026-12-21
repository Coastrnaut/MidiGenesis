# Research: MG-3794

- **Decision**: own dock, own controller, mutual cancel before a load. **Rationale**: both A/B controllers claim the one
  transport as owner `candidate_audition` with the labels "A" and "B" (ab_audition_controller.cpp loadSide/play check only
  owner and label), so two loaded pairs could play each other's material; and Compare's Accept acts on its opened candidate.
  **Alternatives**: a tab in Compare sharing its controller (rejected: Accept while a repair is loaded); a new transport
  owner (rejected: changes the MG-512 transport for one panel).
- **Decision**: the import report is kept by StudioDocument per song number. **Rationale**: `note.hanging` is only
  estimable with the report (src/shell/inspector.cpp hangingNotes); the finding re-matches the note in the song given, so
  an old report is safe with a newer revision. **Alternatives**: re-reading the MIDI file (path may be gone), storing it
  in the project (a format change, out of scope).
- **Decision**: stale check by comparing the canonical song hash on `changed()` only while a pair is loaded; the list
  refresh is coalesced (150 ms) and skipped while hidden. **Rationale**: `changed()` also fires for drags and saves.
