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

## Found when building (2026-12-28)

- MG-5279 already compares song and track by content (`shownSong()`, `trackMark()`), so a version of an earlier session is another song for Keep. The test was green before.
- The arm notes the number of the song shown (`shownSong()`), as the take does, because another branch tells only `changed()`. A version that this session hasn't seen ends the arm.
- A locked track in the song shown doesn't keep the composed song out of the folder (lockedTrackStillSaysWhereTheSongIs).
- On the start screen, Go back shows the review window behind it; it can be used once the start screen is closed. Left as it is.
- `song_` alone doesn't say whether a take's song is back after the same file was loaded again; MG-5279 compares the path for that.

## What is heard while recording (measured, 2026-12-28)

Slot whatIsHeardKeepsItsTempo: a song at 120 plays while a recording runs, then another song at 60 is shown.

| Way | Song on the MIDI output | Player in the window |
|---|---|---|
| Open, Undo, Redo, History | goes on with the old song at 120 to its end | stops at once |
| A tempo change of the same song (MG-5302) | goes on at the old tempo | stops at once |

The count-in click is made when the recording starts and is over before the first note counts; another song during the count-in stops it, because it ends the recording.
Nothing changes over to the new tempo, so the map of the start is right for a recording that another song ends (FR-007). After a tempo change of the same song the notes are placed
with the new tempo, although the output still plays the old one; that stays as it was.

## Shown on the unchanged program

[red-3ac820748b.txt](red-3ac820748b.txt): 36 of 52 rows red.
