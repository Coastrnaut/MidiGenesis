# Research: MG-4883

## Where the lock is asked

- **Decision**: at the press in the window, and as `StructuredRequest::lastCheck` in the job.
- **Rationale**: the press saves the question about the recipient. The last question is asked by every layer that waits, before money is reserved, and by the innermost
  layer right before the connection (MG-4749, FR-024).
- **Alternatives considered**: only at the press (a job can wait long); a check in `requestStructured` (the text planner of the local way doesn't use it).

## What happens after the refusal

- **Decision**: both planners return the refusal, as the structured one already does for a private mark.
- **Rationale**: an offline song could not go in either.
- **Alternatives considered**: the offline plan with a note, as for a failed request: it makes a song that nobody asked for and that is refused at once.

## A song that is no longer open

- **Decision**: the question is about the song, folder and branch of the press, by `composePlace()` (MG-4843). When another one is open, the request goes out.
- **Rationale**: MG-4843 keeps the composed song for its own song; the lock of another song says nothing about it. The locks of the closed song can't be read any more.
- **Alternatives considered**: stop the job when the song is closed: a decision of its own, not about locks. `shownSong()` (MG-4749): it goes by content, so an Undo to an unknown version would count as another song
  and skip the lock. `otherPlaceText()` as a whole: it also reports a changed version, and setting the lock changes the version.

## The window's thread

- **Decision**: `inWindowThread` with a flag that the destructor sets first.
- **Rationale**: the destructor waits for the jobs. Without the flag the job waits for the window and the window for the job.

No third-party source was needed; all facts are read in the code.
