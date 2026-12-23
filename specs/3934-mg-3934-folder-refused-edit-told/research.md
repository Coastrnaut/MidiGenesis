# Research: MG-3934

Read in the code of this branch on 2026-12-22.

## D1: The immediate refusal

- **Finding**: since MG-3931 `StudioDocument::apply` and `setComposition` ask the lock rule against the song shown, before the
  edit reaches the autosave. A refused edit never waits, so FR-001 and FR-002 hold already.
- **Decision**: no new code; tests with the real delay, and the planted fault of the ledger (the check removed).
- `loadSong` does not go through that check. It belongs to MG-3935.

## D2: Where refusals of the folder come up

- **Finding**: four places take the answer of a store: `settleStore` (writer thread), `flushPending` (Undo, Redo, reading the
  version, approval, export, closing), `onSaveTimer` (folder without a writer thread, for example read only) and `retrySave`.
  None of them says anything; they set `lastErrorCode`.
- **Decision**: `FlushResult` carries the labels taken back. One function of the document is called at all four places and
  emits `editsTakenBack(text)` when the list is not empty.
- **Alternative**: a callback inside the autosave. The document already handles every result, and the core would gain a second
  way out.

## D3: An edit with no delay

- **Finding**: with a delay of 0 a refusal goes back to the caller of `apply`, who shows it. Edits that waited after a failed
  save are taken back with it.
- **Decision**: `commitEdit` emits the signal only when more than the caller's own edit was taken back.

## D4: How it is shown

- **Finding**: `NotificationHub` keeps every new status bar text as a notice, and equal texts count up in one notice.
- **Decision**: the window writes the text to the status bar and nothing else. A second post would make two notices.

## D5: The words

- **Decision**: made in the core, so that they can be tested there. Another writer: "the song was changed elsewhere". Read only:
  "the song folder is open for reading only". Every other code: the words of the folder. The names are joined as the badge
  already does for its label, with 300 characters at most.

## D6: A store that changes nothing

- **Finding**: `finishAsync` clears the waiting list on `ws.bridge.noop`. The folder is unchanged then, so the newer edits still
  have the base they were made on.
- **Decision**: only the store in progress is dropped. Newer edits stay, the status goes back to "Unsaved changes" and the
  delay is armed again. Without newer edits everything is as today.
- **Synchronous store**: `flush` writes all waiting edits in one go, so nothing can wait beside it. No change.

## D7: Undo and Redo

- **Finding**: both return silently when the waiting edits cannot be stored, and when the folder refuses the undo itself.
- **Decision**: the first case is told by D2. For the second they emit `undoRefused(text)`, and read the song again when another
  writer changed it, as an edit does.

## D8: A failure that came before

- **Finding**: "Save failed" stays until the next stored version (MG-337). When edits wait after a failed save and are then taken
  back, the status still says failed.
- **Decision**: left as it is. It reports the earlier fault of the storage, not the refusal, and MG-337 asks for it.

## D9: MG-3928

- The matrix of story 1, scenario 3 is in that feature's `test_roll_region_lock`. This feature adds the case "song folder with
  the normal delay" to it, once its commits are final on their branch.

## D10 - Closing the window (found while implementing)

- Decision: the close sequence can stop after a refused edit (`ShutdownInputs::stopWhenTakenBack`), and only the window's own
  close asks for it. The notice then ends with "The window stays open; close it again to leave."
- Rationale: MG-345 reports a refused edit and closes, so the notice would go away with the window. Nothing waits any more, so
  the question "save again or discard" has no meaning, and the next close is a normal one.
- Alternatives: store the edits before the close sequence (a second try after a failed save would hide the failure that
  MG-345 and RP-178 ask about); a dialog (a second way to tell the same thing).
- Not changed: the end of the computer's session and every other caller close as before.
