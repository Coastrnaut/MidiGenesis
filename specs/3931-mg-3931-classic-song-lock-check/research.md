# Research: A lock holds in a classic song as it does in a song folder

Source: reading `src/workspace/service.cpp` (prepare), `src/workspace/document_bridge.cpp`, `src/gui/document.cpp`,
`src/orchestration/lock_check.cpp` and `state.cpp` at e1c8842c34. No outside source is needed.

## D1. One function or a second check in the document

- Decision: move the rule out of `prepare` and call it from both.
- Rationale: FR-002. Two copies drift; MG-3558 found five different copies in the command line.
- Alternatives: call `checkLocksBeforeSaving` in the document. Rejected: other code (`locks.refused`), no lock-only step,
  no unlocking.

## D2. How the document knows that a step changes locks

- Decision: from the two songs, as `gestureKind` does for a folder: the sets of lock keys differ (`LockDelta`).
- Rationale: panels need no new argument, and both forms decide alike. `gestureKind` and `prepare` use the same function.

## D3. Loading

- Decision: `loadSong`, `load` and the plain Undo and Redo do not call the rule in a classic song. `setComposition` calls
  it and returns whether the song was taken; after this change only tests and `approve` use it.
- Decision: the comparison uses `loadForComparisonWithoutLockCheck(song, CompareLoadKey)`. The key has a private constructor
  and names the comparison panel as its only friend, so any other caller fails to compile. A source scan in the test also
  fails when a second file names the function.
- Alternatives: a flag argument on `setComposition`. Rejected: easy to pass by mistake.

## D4. The question of MG-2213

- Decision: the rule runs first, in both forms. What is left for the question are locked tracks, because locked sections
  and regions with another tempo, metre or key are refused by the rule ("heard as before").
- Consequence: an unreadable region lock record is refused by the rule too. `tempoKeyLockWarning` itself is unchanged.

## D5. Mute, solo and group of a locked track

- Fact: `lockViolations` compares whole tracks, so it refuses these three. A classic song allows them today (specs 438 and
  516 say they stay available).
- Decision: the rule takes `ListeningAids::Allowed` or `Strict`. The classic song passes Allowed for edits. The service passes
  Strict until MG-3938. Approvals are always strict.

## D6. Cost

- Decision: when the song before the step holds no lock at all, the rule answers at once; only an approval still looks for
  added locks. The answer is the same, because each part of the rule starts from a lock of the song before.
