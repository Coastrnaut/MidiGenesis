# Research: MG-4843

## R1 What identifies the version

- Decision: `StudioDocument::revisionToken()` at the start and at the end.
- Rationale: it stores waiting edits first, so an edit made before the start is part of the noted version and does not look like a change later. It counts every change in both modes.
- Alternatives: `displayToken()` changes when a waiting edit is stored, without any new edit; the content hash alone cannot tell two empty songs apart.

## R2 Why the token is not enough

- Decision: compare the song number, the folder and the branch id too.
- Rationale: two new song folders can have the same first token (same number, same content). A new branch has the token of the one it came from.

## R3 Where it is compared

- Decision: in the handler at the end of the job, not in `placeComposedSong`.
- Rationale: `placeComposedSong` is also the step of "Use the composed song", which is the person's decision.

## R4 The classic layout

- Decision: a menu entry in both layouts instead of a question in a window.
- Rationale: the job ends at any moment; a question would interrupt the person's work. The menu entry works for the lock case (MG-3935) too.
- Alternatives: save the song to a file on its own: writes where the person did not ask.

## R5 The question about unsaved changes

- Decision: `askBeforeOtherSong` before a kept song replaces another project than the one it was made for.
- Rationale: the same question as for opening a library entry (MG-4349). For the song it was made for, Compose has never asked, and Undo brings the earlier song back.
