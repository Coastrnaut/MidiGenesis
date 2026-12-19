# Research: MG-2057

## R1 Which shared handler serves both routes

- Decision: the shared workspace command `snapshot.read` (src/workspace/commands.cpp), reached by the command line through
  `studio do snapshot.read` and by MCP through the existing `command()` helper of the song tools.
- Rationale: it is the one contract both hosts already use (`song.info`, `song.history` go through it); it returns the
  branch record, revision, token, plan state and canonical score.
- Alternatives: a new MCP-only reader, or adding branch arguments to the session `score.*` tools. Rejected: opened project
  files have no branches, and a second reader would not be shared.

## R2 Where the summary comes from

- Decision: parse the canonical score the command returns (`compositionFromJson`) and build the summary from it; the
  optional `score` text is that canonical score dumped.
- Rationale: summary and score text describe the same returned version; canonical JSON dump equals what `song.read` sent
  before (`toJson(score).dump()`).
- Alternatives: read the snapshot a second time for the summary. Rejected: two reads, could differ.

## R3 How to test the command-line route without Qt

- Decision: call the shared command entry point in process with the command-line actor, as `studio do` does.
- Rationale: same handler; the check stays Qt-free and runs in every preset.
