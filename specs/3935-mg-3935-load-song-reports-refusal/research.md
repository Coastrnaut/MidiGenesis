# Research: Import, Open, Compose and New say so when the song was not replaced

## D1 - The store answers before the screen changes

- Decision: in a song folder `loadSong` stores the waiting edits (`flushPending`), then the new song with `DocumentBridge::edit`,
  both on the calling thread.
- Rationale: approvals, undo and restore do the same today. One command, one answer.
- Alternatives: show the song and wait for the delay (today; the false "Imported"); check the locks first and store later (the
  folder has more reasons than locks); ask the writer thread and wait for it (the same wait with more parts).
- Cost: one synchronous store of a whole song, as an approval has. MG-547 moved the store off the thread for drags, which
  stay as they are.

## D2 - A failed store leaves nothing waiting

- Decision: the new song never becomes a waiting edit. The status "Save failed" is not used, because the song on screen is stored.
- Rationale: a waiting song would be on screen without being stored, and the text "not stored" would have to explain that.
- Exception: when edits that waited before cannot be stored, they go on waiting and the status says failed, as MG-342 has it.

## D3 - The words

- Decision: the code of the folder's answer is kept. For the two lock codes the message is replaced by `orch::brokenLocks`, which
  names each lock in words; at most five, then the number left out. The window adds what happened and the ways on.
- Rationale: the folder's own message speaks of "a lock_change" there, because an imported song has no locks.

## D4 - The project path

- Decision: `detachPath` is called on success only, by the commands that call it today. Compose does not call it, as today.

## D5 - The kept song

- Decision: `MainWindow` keeps the last composed song that was not put in place, with the lines of its success text (fallbacks,
  repairs). `useComposedSong()` puts it in place by the same helper as Compose and then shows the usual text.
- Offered by: the notice (a warning with the button "Use the composed song") and the Compose page.
- Alternatives: a menu command (a new entry in six catalogues for something that is rarely there); storing it as a candidate of
  the song (the version list then holds a whole other song, and closing keeps it; a larger change of meaning).

## D6 - The notice of the job

- Decision: the notice "Compose ...: done" is replaced in place by the refusal. `NotificationCenter::replace` does it without
  counting it as a repetition.
- Rationale: the job is done, but the person reads "done" as "the song is there" (FR-008). The list of jobs still says done.

## D7 - The Compose page

- Decision: a new state `Kept` between `Creating` or `Created` and `Created`. The page hears about it from the window by a signal,
  because its own slot on the end of the job runs first.

## D8 - Tests that expect the old order

- `test_document_workspace` `refusedSongIsNotAnnounced` (MG-1562) expects that with a delay the refused song is shown first. It
  now expects the refusal at once and no announcement. That is a stricter form of what MG-1562 asked for.

## D9 - Recovery

- Decision: `recover()` returns the status of `loadSong`. It is offered for classic songs only, where loading cannot be refused.
