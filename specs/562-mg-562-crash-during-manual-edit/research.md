# Research: MG-562 Crash during manual edit

Notes and sources: [docs/round3/research/mg-562-crash-during-manual-edit.md](../../docs/round3/research/mg-562-crash-during-manual-edit.md).

## R1 Drive the real document, not the core autosave alone

- **Decision**: the helper uses StudioDocument's public API, so the debounce timer, the badge and the attach/flush paths
  are the studio's own. No edit to src/gui/document.* (parallel agent).
- **Alternatives**: drive ws::EditAutosave directly (misses the document's timer and attach path).

## R2 Deterministic debounce window

- **Decision**: no event loop runs between the completed edit and the kill, so the autosave timer cannot fire; the badge
  reads "Unsaved changes" at the kill. The bound is shown separately: 2600 ms of event processing (beyond the 2000 ms
  maximum delay) stores the edit.
- **Limitation**: host load can delay timers but not make them early; a delayed timer would make the bound check fail
  loudly, not pass wrongly.

## R3 Statement-level kills of the edit commit

- **Decision**: dry run counts the statements of C's write transaction on the document's store; kill before and after
  each; only after the COMMIT statement ran may C be shown.
