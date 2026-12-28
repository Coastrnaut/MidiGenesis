# Research: MG-4362

- R1 US1/US4: note, not wiring. Wiring is a new capability (needs its own id). Alternative: wire now (rejected: scope).
- R2 US5: struck. The real send is in `src/ai/factory/factory_run.cpp`: `writeRecord` (`saveAtomic`, flushed) comes before `sender->send`, and a failed write ends the run
  with nothing sent. Shown by `core.factory_drills` and `core.util_save_atomic_faults`.
- R3 US6: decision: prove the setting by the fingerprint, store nothing. Why: `kAuditRecordFields` is an exact list that the privacy guide repeats; a new field would need
  new guide text, and old records would stay unnamed. Alternative: a stored `settings` object (rejected). Cost: at most about 100 fingerprints, only when a replay has already failed.
- R4 US7: `lock_check.cpp:327` gives `region:malformed`; the window can't unlock what it can't read. The cause travels as a value, because the texts are translated and
  change (MG-4740 changes them).
- R5 US3, Models panel: decision: the panel uses the result of the store's `remove` itself and then reads once, only to add "still stored". Why: a store
  tells "not found" (nothing deleted) from "failed", while a read says nothing about a fault. Alternative: call `AiAccountService::removeKey` (rejected for
  now: at c4f3744e99 it still reports a failed delete of an unreadable key as "nothing stored"; MG-4823 repairs that on its own branch).
- R6 US3 and MG-4855/MG-4741: that branch adds "Key not removed: ..." to the same function for one error code (a test run's refused store name). Where both meet,
  this feature's sentence covers that error too; the extra line goes, and `test_mg4741_window_default_store` looks for the common sentence.
- R6 US7: decision: `LockInTheWay {why, readable}` made where the song is read. The check before a repair runs while the request waits; its cause is kept in a member of the
  song flow, because the failure that travels back holds only a code and a text. Alternatives: a second failure code (it would be stored in the song's plan records, so
  rejected); reading the locks again when the message is shown (the song may have changed, rejected). Checked again against the constitution: no send is added, a refusal
  stays a refusal, no text to an AI changes.
