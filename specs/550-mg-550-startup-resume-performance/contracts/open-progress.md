# Contract: open progress and cancellation (MG-550)

| Item | Behaviour |
|---|---|
| `attachWorkspace(dir, title, observer)` | observer called before each phase in order Lock, Database, Head, RecoveryScan, [Recovery], SessionStart, Services, then Done; Recovery only when the previous session needs it and the opener is writable |
| cancel (observer returns false) at Lock/Database/Head/RecoveryScan, or at the start of Recovery (before its marks are written; convergence T014) | returns `doc.open.cancelled`; project lock released; document not attached; no checkpoint, revision, recovery mark or event written (existing current-schema workspace: database file bytes unchanged) |
| cancel request at SessionStart/Services | ignored (open completes); a request made while Recovery is writing is not consulted until SessionStart |
| failure | the error code as today; observer sees no Done |
| studio | progress dialog after 500 ms; label = phase text; value = fraction x 100; Cancel disabled for non-cancellable phases; status "Opening the song workspace was cancelled; nothing was changed." |
