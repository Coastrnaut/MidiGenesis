# Data Model

## ProposalContext
- `baseRevision` (RevisionId), `baseToken` (string, RevisionToken text) of the version the proposal read.
- `scopeTracks` (StableId list, ascending), `begin`, `end` (Tick, [begin, end)).
- `readTracks` (StableId list): other tracks read; default empty.

## ContextFinding
- `kind`: chords | key | meter | form | scope | track.
- `bars`: 1-based bar numbers, ascending, unique (empty for whole-song key/meter changes before the scope: then the
  first affected bar).
- `tracks`: StableId list for scope/track kinds.
