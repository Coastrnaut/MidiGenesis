# Research: A take is kept on the track it was played for

## Which song a take belongs to

- **Decision**: `StudioDocument::shownSong()`, and the same project file as a second way.
- **Rationale**: it follows Undo and Redo back to the song, an edit keeps the number, and an unknown version from the history counts as another song. A project file opened again gets a new number, but it is the same song; `path()` is emptied whenever another song replaces the one of the file.
- **Alternatives considered**: `openedSong()`: an unknown version from the history counts as the song shown. The number of the track alone: every song numbers its tracks from 1.

## Where the notes go when the track is gone

- **Decision**: nowhere; the take waits.
- **Rationale**: the acceptance says so, and Undo brings the track back.
- **Alternatives considered**: the track armed now (MG-4499's draft): notes would reach a track they were not played for.

## Asking before closing, and a crash

- **Decision**: not here; see Limits in the spec.
- **Rationale**: closing has its own id with a finished spec and new words; a crash needs a store of its own, a question at the next start, and a change of MG-522 FR-012.
