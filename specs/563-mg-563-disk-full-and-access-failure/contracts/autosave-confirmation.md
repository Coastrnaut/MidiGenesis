# Contract: autosave confirmation of an uncertain save (MG-563)

`FlushResult EditAutosave::flush()` (and `retry()`), addition to the MG-342 contract:

- When `DocumentBridge::edit` is refused with `ws.service.stale`, the bridge is refreshed. If the refreshed head's
  score serializes (canonical JSON) exactly like the pending copy, the pending copy is cleared,
  `SaveTracker::committed(head.token)` is called and the result is `{Committed, commit = nullopt, confirmed = true}`.
  No version is written.
- Otherwise the MG-342 refusal rule is unchanged (pending discarded, `Refused`, error ws.service.stale).

`void MemoryWorkspaceStore::reportNextCommitFailedForTest()` (test hook): the next `commit()` publishes the transaction
and then returns `ws.store.io` ("commit outcome uncertain (test hook)").

Test-only child tool `fault_lock_holder <db>`: opens the file, executes `BEGIN IMMEDIATE`, prints `locked`, waits for a
line on stdin, rolls back, prints `released`, exits 0 (exit 2 on any failure).
