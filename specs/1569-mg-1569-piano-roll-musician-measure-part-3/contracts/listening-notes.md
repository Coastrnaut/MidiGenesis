# Contract: listening notes (MG-1569)

- `saveListeningNote(song, ids, spec, actor, at)` -> ListeningNoteView | orch.listening.not_permitted | orch.listening.text | orch.listening.pair | orch.listening.candidate | ws.*
- `editListeningNote(song, ids, id, text, actor, at)` -> new version, links unchanged.
- `listeningNote(song, id)` -> view with links; `listeningNotes(song, task)` -> latest version per note, oldest first.
- RevisionRequestSpec.listeningNote / PreferenceInput.listeningNote: optional id; key `listeningNote` written only when set; orch.revision.note / orch.preference.note when it names no note of the task.
- Status texts: "Listening note saved", "No answer yet (<state>)", "Revision <id>, not the current head", "The candidate's revision is missing; nothing was opened".
