# Data model: MG-4457

No stored data changes. In memory:

- **File of the song shown** (`StudioDocument::path()`): empty, or the project file Save writes without asking.

| Event outside a song folder | File afterwards |
|---|---|
| Open project, Save to a file | that file |
| Edit, Undo or Redo of an edit | unchanged |
| Another song through `loadSong` | empty |
| Undo or Redo to another song | empty |
| First approval of a session from a brief | empty |
| The change is refused, fails or is cancelled | unchanged |
