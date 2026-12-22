# Data Model: MG-2179

## NewSongRequest
| Field | Type | Rule |
|---|---|---|
| title | string | trimmed; empty after trimming → "Untitled song" (`composer::kUntitledFolder`) |
| route | NewSongRoute | wizard / ai_window / cli |

## New-song mark (in the `workspace.created` event payload)
| Field | Type | Rule |
|---|---|---|
| newSong.route | string | "wizard" / "ai_window" / "cli"; absent for songs created any other way |

## InitialWorkspaceSummary
| Field | Rule |
|---|---|
| title | workspace record title |
| branches | list of (name, kind), sorted by name; a new song has exactly main/Main |
| first | sequence-1 version: envelope, score, constraint, lock hashes; plan state; author; reason; track count |
| eventKinds | sorted kinds of events that name the first version |
| route | the mark's route or absent (reported, not compared) |

## Comparison
`compareInitialWorkspaces(a, b)` returns the list of differing field names (empty = equal); `route` is never compared.
