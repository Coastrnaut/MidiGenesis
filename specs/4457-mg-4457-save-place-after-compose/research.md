# Research: MG-4457

Read on 2026-12-23 at e9b9132ba0.

**Every way that replaces the whole song outside a song folder**

| Way | Path today | After |
|---|---|---|
| Compose offline, with Claude, with the local model, made offline after a failed AI plan (`startComposeJob` -> `placeComposedSong`) | kept: the fault | dropped in `loadSong` |
| "Use the composed song" (`useComposedSong` -> `placeComposedSong`) | kept: the fault | dropped in `loadSong` |
| Import MIDI, song text, library bundle, File > New | dropped in the window | dropped in `loadSong` |
| Open project, library project | the opened file | same |
| New AI song (`ai_new_song_window`, New song... page), Compose with AI (`ai_song_flow`) | a new song folder, no path | same |
| Composer session started from a brief (`ComposerSessionService::approveProposal` -> `approve`) | kept: the fault, the session starts from its own seed plan | dropped at the first approval |
| Composer session from a plan, Load MGL plan, workbench proposal | kept | same: the plan is edited for the song shown |
| Undo, Redo to another song | kept: a file saved for the composed song would get the old song | dropped in `stepClassic` |

- **Decision**: drop the path in the document. **Rationale**: one place, also for ways added later. **Alternatives considered**: a `detachPath()` in
  `placeComposedSong` only (leaves Undo and the next new way open); remembering a path per song (the lead decided that Undo doesn't bring it back).
- **Decision**: the session's song doesn't become a new song number in the document. **Rationale**: a session keeps reading the private marks of the
  song number it started with (`privateMarksSource`); with a new number, a part marked private later would not be seen by the running session.
