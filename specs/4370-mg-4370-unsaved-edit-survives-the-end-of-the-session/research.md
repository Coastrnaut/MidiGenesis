# Research: MG-4370

All points were read in the code at `integ/gate-1-ready` 98f07900c8. "Read" means not run.

## R1. How the edit is lost today (read)

- `src/gui/mainwindow.cpp:697`: Windows' signal (`commitDataRequest`) calls `StudioDocument::shutdown()` without the choice to stay open.
- `src/workspace/shutdown.cpp:21-29`: `flush()` is refused. In keep mode the steps stay pending; otherwise they are dropped. A refusal does
  not clear `ok`, so step 4 writes the close checkpoint and `clean` is true.
- `scanRecovery()` then finds a close checkpoint at the head: "clean", no question.
- A failed save (`Failed`) clears `ok`: the next start asks "Recover song", but the edit is in no file.
- Edits that wait for their first save and are refused at that moment are taken back (`takenBack`), also with a normal record.

## R2. Where the edit is kept

- **Decision**: a file of its own in the song's folder, `kept-edits/<id>.json`; when that fails, in the studio's data folder with the song's id.
- **Rationale**: a failed save means that the song's database can't take a write, so the database can't be the place. The folder and the
  field names are those of MG-4259's data model, so that MG-4259 extends this file and not a second one.
- **Alternatives**: a checkpoint draft in the database (fails with it, and drafts are bounded and shown elsewhere); the classic journal
  `recovery.mgj` (one file for all songs, and the question of MG-4350 never reads it; ledger note); a draft branch at the end of the session
  (needs a write to the database, and a refused edit would become a version without the person's word).

## R3. When it is written

- **Decision**: 250 ms after the save state changes while edits are unsaved, and at once at the end of the session. Written again only when the
  edits changed.
- **Rationale**: a crash gives no signal. One writing holds the whole song (the classic journal does the same every 60 s).
- **Alternatives**: only at the session's end (AC-1 would hold, but a crash would still lose the edit); on every gesture (slow for long songs).

## R4. Which close is normal

- **Decision**: refused and kept: normal. Failed: not normal. Kept nowhere: not normal. (Clarification 1.)
- **Alternatives**: never normal while an edit is unsaved: then "Recover song" comes first and the offer second, for a song that is whole.

## R5. After the signal

- Qt answers the signal, then ends the program; ending it closes the windows, and a closing window with unsaved edits asks (MG-345, MG-3934).
  That question would block the end of the session. (Qt 6's behaviour from its documentation of `QGuiApplication::commitDataRequest` and
  `QCoreApplication::quit`; not measured here.)
- **Decision**: after the signal the window remembers that the edits are kept; its close then accepts. The next edit clears this.

## R6. Putting back

- **Decision**: branch and version unchanged: an ordinary edit through `commitEdit`, so locks, Undo and labels are the usual ones.
  Otherwise `WorkspaceService::commitOnNewBranch` from the version the edits were made on: branch and version in one transaction (MG-4109),
  so a refusal leaves nothing behind.
- **Alternatives**: joining with the newer version (MG-4259); storing on the newest version (would undo the other writer's work).
- The new branch is an ordinary alternative named "Unsaved edits <local date and time>", with a number when the name is taken.

## R7. Already stored

- The program can end after the save and before the file is removed. When the head holds the same music, the file is removed without a question.

## R8. Doors

- `MainWindow::afterSongAttached()` runs after every opening (MG-4350). The offer is its last step.
- The question comes only where "Recover song" comes: `Options::workspaceRecoveryPrompt`.

## R9. Tests that show today's behaviour as wanted

- `tests/core_standalone/workspace_shutdown_check.cpp` (a refused edit doesn't block the close): the edit is dropped there, not kept; it stays
  as it is. `tests/gui/test_studio_shutdown.cpp`: failing store, cancel and close anyway stay as they are.
