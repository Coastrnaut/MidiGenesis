# Research

## R1 When does the fault show?

- **Decision**: exactly one edit waits, and storing it runs on the window's own thread.
- **Rationale**: `EditAutosave::flush()` drops the waiting song and shows the stored one, another object (`shownReplaced`).
  When the store was handed to the second thread, `finishAsync()` mostly keeps showing the same object, so the old program was
  right there by luck. `StudioDocument::flushPending()` waits for a store that is under way and only then uses `flush()`.
- **Alternatives considered**: the normal setting with the second thread and a race: not certain, so rejected.

## R2 How is the edit held back?

- **Decision**: `setOffThreadStoreAllowed(false)` and `setAutosaveOptions` with a pause of 2000 ms, the longest allowed;
  then edit and command without event handling in between. `hasPendingEdits()` is checked before and after.
- **Rationale**: the pause is a Qt timer, and a Qt timer needs event handling. `test_document_workspace` sets the pause the same way.
- **Alternatives considered**: a new switch in the program for tests: rejected (FR-006).

## R3 Does the extension's answer handle events?

- **Decision**: enable it and use it once before the edit.
- **Rationale**: starting the extension's program is the slow part. After that it answers in some milliseconds, far below 2 s.
  If the pause did run out during the answer, the test would stay green without proving anything; it would not turn red.

## R4 How is "made on the song with the edit" checked?

- **Decision**: motif: `proposal()->baseToken` is the version after the store and `proposal()->base` holds the changed note.
  Extension: `acceptSelectionProposal()` succeeds, which it does only when the version is still the one the proposal was made
  on; then both the edited note and the new notes are in the song.
- **Rationale**: no new window function is needed.

## R5 Red on Windows

- **Decision**: said openly in the spec's Limits. Not tried: there is no Windows machine here.
- **Rationale**: for the extension the old line is right with the Windows compiler's usual order. For the motif the old program
  reads memory that was given back; what is found there isn't fixed.
- **Alternatives considered**: filling the memory again on purpose from a signal, so that the old values are surely gone:
  rejected, it would test the memory manager and is still not certain.
