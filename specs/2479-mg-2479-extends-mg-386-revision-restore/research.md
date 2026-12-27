# Research: MG-2479

## R1 Where the old version's music comes from
- Decision: `snapshotAt(target)` (verified envelope, same as `previewRestore`'s target), copied into the Audition.
- Rationale: one verified read; the song is never touched.

## R2 Proving browsing writes nothing
- Decision: compare `browseState` (head token, branch id, undo depth, position) before and after, plus the store's revision count via `history(branch, 1000)` size and the latest sequence.

## R3 Position
- Decision: a plain value passed through; the library never owns the transport (clarification).

## R4 Planted copies
- Decision: (a) a browse that calls `restoreVersion` on one previewed version (writes) or returns position {0,false}; (b) an audition that commits the target's envelope into the song. Both must fail `sameBrowseState` / the song-unchanged oracle.
