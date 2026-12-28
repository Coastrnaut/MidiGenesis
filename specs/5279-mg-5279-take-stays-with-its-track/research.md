# Research: A take is kept on the track it was played for

## Which song a take belongs to

- **Decision**: `StudioDocument::shownSong()`, and the same project file as a second way.
- **Rationale**: it follows Undo and Redo back to the song, an edit keeps the number, and an unknown version from the history counts as another song. A project file opened again gets a new number, but it is the same song; `path()` is emptied whenever another song replaces the one of the file.
- **Alternatives considered**: `openedSong()`: an unknown version from the history counts as the song shown. The number of the track alone: every song numbers its tracks from 1.

## Which track is the take's

- **Decision**: a mark that the document gives each track for this session (`StudioDocument::trackMark`).
- **Rationale**: Undo brings back the song's earlier number counter, so the next new track gets the number of the one that was taken out. The mark tells them apart, also with the same name, and Undo and Redo bring back the marks of the state they show.
- **Alternatives considered**: number and name: wrong for two tracks of the same name. Remembering that the track was missing once, and trusting only Redo: the same idea, but for one track only and with more cases. A lasting id in the song's file: changes every song.

## Where the notes go when the track is gone

- **Decision**: nowhere by themselves; the take waits, and the person can give it to the armed track.
- **Rationale**: the acceptance says that it waits. Undo can bring the track back, but not always: after a new edit there is no Redo. Without a way on, Discard would be the only button left.
- **Alternatives considered**: the track armed now (MG-4499's draft): notes would reach a track they were not played for.

## Asking before closing, and a crash

- **Decision**: not here; see Limits in the spec.
- **Rationale**: closing has its own id with a finished spec and new words; a crash needs a store of its own, a question at the next start, and a change of MG-522 FR-012.
