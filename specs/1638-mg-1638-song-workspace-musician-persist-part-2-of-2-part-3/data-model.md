# Data model: MG-1638

- `enum class DraftReopenState { None, Compiles, Broken, Unreadable }`; names "none", "compiles", "broken", "unreadable".
- `struct DraftReopenReport { DraftReopenState state; std::optional<int> line, column; std::string firstError;
  RevisionId acceptedRevision; std::uint64_t acceptedSequence; std::string sentence, songHeard; }`; `songHeard` is the end of the sentence that
  names the version.
- `Result<DraftReopenReport> draftReopenReport(WorkspaceService&, std::string_view branch = "main", const Snapshot* heard = nullptr)`:
  read-only; `heard` is the version the window shows when it is not the newest.
  Errors: `ws.service.branch`, `ws.store.*`, `ws.blob.*` (store failures only; a damaged draft is a state, not an error).
- Sentence (no paths): "An unsaved song-text draft was restored to the editor; it has an error (line L: MESSAGE), so it isn't in the song yet. The
  song you hear is version #N." / "...; it has no error, but it isn't in the song yet. ..." / "A saved draft could not be read and
  was not restored. It can hold the song text, the brief and the composer session. What is stored of it is kept in the song
  folder (CHECKPOINT). ..." / "" for none.
- Notice: key `draft:reopened`, source Save, title "Unsaved song text" (broken: Warning; compiles: Info) or "Saved draft not
  restored" (key `draft:unreadable`, Warning); its text is the sentence.
- When the editor kept a typed text (read-only song): "This branch has an unsaved song-text draft. The editor keeps the text you typed
  instead, because nothing is stored in a song that is open read-only. The song you hear is version #N."
