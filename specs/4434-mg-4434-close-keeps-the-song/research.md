# Research: Closing with Save keeps the song you chose to save

Read at 689a04e588 (the base of the branch), without a build.

## R1. How is the first song lost today?

- `closeEvent` (mainwindow.cpp:3304-3311): asks, then `askSavePath()`, then `doc_->save(p)`. `getSaveFileName` runs its own event loop, so
  `JobManager::jobFinished` arrives and `placeComposedSong` -> `replaceSong` -> `takeClassic` puts the composed song in place. `save` writes that song,
  the journal is deleted, the window closes, and Undo ends with it.
- `newSongCommand` (:3225): `saveCommand()` has the same order. Undo still has the first song, two steps back, but the star is gone: the empty song of
  File > New after a saved song is not asked about (MG-4349 FR-007), so the next open or close ends Undo without a question.
- `saveCommand` (:2230) on its own: the other song gets the file, the star goes, and closing no longer asks.
- With a file of its own the song needs no file window, but the question is open for as long as the person thinks. A job that ends then has its song written
  over the file of the first one, so the version saved earlier is lost too.
- The journal is no help: `save` and a normal close both delete it, so the next start offers nothing.
- `askBeforeOtherSong` (:2407): repaired by MG-4349, with code of its own.
- The questions of closing and File > New are open event loops too: an answer Discard for the first song would drop the one that came meanwhile.

**Decision**: compare after the file is chosen, in one function for all four; ask again when the song changed during the question.
**Alternatives**: write the first song from a copy taken before the question (then the file and the window differ, and the star would lie about the song
shown); hold back jobs while a question is open (the kept song of MG-3935 exists for that, but every other way to change the song would need it too).

## R2. What is compared?

`StudioDocument::revisionToken()`: outside a folder a counter that every change, Undo and Redo raises (document.cpp:151). MG-4349 uses it.
**Decision**: the token. **Alternative**: compare the music (slower, and a step back and forth would count as no change, which helps nobody).

## R3. Does a song in a folder need this?

No. `closeEvent` stores through `shutdown` without a file window. The recovery copy in its question writes the song shown: `loadSong` in a folder first
stores a waiting edit (`storeSong`, document.cpp:551) and refuses the other song when that fails, so the edit is either a version or still shown.

## R4. Which other places ask for a file and then write?

All callers of `getSaveFileName`, `getExistingDirectory` and the path providers in src/gui: mainwindow.cpp:822, 828, 841 and :2612 (exports),
:895 and :916 (restore, import archive), :906 (archive), :1715 (recover), :3184 (recovery copy), export_assistant_dialog.cpp:105 (guided export),
arrangement_template_panel.cpp:191 (writes `a.result`, copied before the file is chosen), evaluation.cpp:272 and :277, generator_browser.cpp:301,
factory_panel.cpp:126 and :312, quick_start_wizard.cpp:142. The album panel asks for no file to write.
**Decision**: none can lose the song shown, because none clears the star, the journal, Undo or the window. They are listed in FR-010, not changed.

## R5. Which tests hold the present words?

test_new_song_unsaved.cpp:86 and :108 compare "Nothing changed: the song is as it was." for Cancel and for no file: kept. No test compares the words of a
save that fails while closing (there were none).

## R6. Found beside this

`closeEvent` asks about AI replies that are only in the window (MG-3939) before it asks about the song. A reply that arrives while the later question or
file window is open is not asked about, and closing drops it. Not built here; reported to the lead.
