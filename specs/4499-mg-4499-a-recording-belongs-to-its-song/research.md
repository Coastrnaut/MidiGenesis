# Research: A recording belongs to its song

## R1 How is "another song" recognised?

- **Decision**: by the document's own count of songs.
- **Rationale**: it already covers opening, import, New, composing, Undo, Redo and earlier versions, and tells of it with `songLoaded` or `projectOpened`. The composer session and the
  editors use the same signals.
- **Alternatives**: the title or path (two songs may share them); a hash of the notes (every edit changes it).

## R2 Where is the question asked?

- **Decision**: in `askBeforeOtherSong()`, plus New and the kept composed song, which have questions of their own.
- **Rationale**: project files, recent songs, New song... and new AI songs reach it through the document; import, song text and library call it directly.
- **Alternatives**: in `loadSong()`: a composition that ends would interrupt the person who plays.

## R3 Tempo

`stop()` places the notes by the tempo of the song shown at that moment. `changed()` comes before `songLoaded()`, so with an armed number that the new song lacks, today's handler
stops the take by the new song's tempo. The noted map avoids this on every way.

## To check first when building

- MG-4461 may have given `mayLoseRecordedTake()` another shape. Then its shape counts; only the purpose is added.
- Loading exactly the version that is shown gives it a new song number (`startSong()`). A take that waits without a question (window without a notice area) could then not return to its
  song by Undo. If the test shows it, compare the version key as well.

## Not reproduced

The fault was read in the code. The first task shows it.
