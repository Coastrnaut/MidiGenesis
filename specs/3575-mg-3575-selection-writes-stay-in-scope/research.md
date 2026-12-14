# Research: MG-3575

- Decision: build on `makeScopedProposal`, `regenerateRegion` and `resolveFreshNotes` (src/generators/edit.cpp). Rationale: the scoped check, lock rules and collision rule exist and are tested (MG-1059/1060). Alternatives: a new check in the window (rejected: not reusable, Qt).
- Decision: Ctrl+R keeps only new notes starting in the exact selection. Rationale: the steer asks to refuse spill beyond consent; the engine needs whole bars, the song does not. Alternative: show the expanded bars and take them on accept (rejected: changes more than the person selected).
- Decision: the extension adds and never erases. Rationale: deleting notes the person did not ask to delete is the reported fault; deletion by hand stays. Alternative: erase only inside the selection after confirmation (rejected: a second prompt for the same thing).
- Decision: accept through `StudioDocument::approve`. Rationale: one path that names the base and rechecks locks in the workspace (service.cpp compare-and-commit). Alternative: `apply` with a lambda (rejected: no base check).
