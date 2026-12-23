# Research: MG-2179

## R1 Where the shared step lives
- Decision: src/composer/new_song.cpp (mg_core).
- Rationale: quickstart.h already holds `kUntitledFolder`, `proposeFolderName` and `checkLocation` used by two routes;
  the CLI links mg_core; Qt-free.
- Alternative: a StudioDocument method only - the CLI could not use it.

## R2 How a bypass is detected
- Decision: an added `newSong: {"route": "wizard|ai_window|cli"}` field in the `workspace.created` event, written only by
  the shared step through a new optional `createdEventExtra` argument of `WorkspaceService::create` (default empty, so
  every other caller is unchanged).
- Rationale: a direct `WorkspaceService::create` call writes the same first version and reason, so content alone cannot
  show a bypass. An added JSON field does not change existing readers (events are read by kind).
- Alternative: a new event kind - more readers to teach; rejected.

## R3 What "same initial workspace" compares
- Decision: InitialWorkspaceSummary = title; branches (name, kind); first version (sequence 1): envelope, score,
  constraint and lock hashes, plan state, author, reason; the set of event kinds whose payload names that first version.
  Excludes ids, times, drafts, checkpoints, later versions, and the route field itself.
- Rationale: content hashes are deterministic for an empty `Composition{}`; the planted extra track changes the score
  hash and the summary names `score` and the track count.

## R4 The studio input route
- Decision: extract `createInputSong` in studio_core.cpp so the Qt-free check can call it and read the in-memory song
  before import; the empty-title default changes from "studio" to "Untitled song" (Clarifications Q2). The no-input
  in-memory "studio" workspace at studio_core.cpp:1114 is a scratch song for commands that need none and stays.

## R5 The CLI title rule
- Decision: `--title` stays required (usage unchanged); a title that trims to empty gets "Untitled song".
