# Research: MG-4362

- R1 US1/US4: note, not wiring. Wiring is a new capability (needs its own id). Alternative: wire now (rejected: scope).
- R2 US5: `flush()` leaves bytes in OS buffers; durability needs FlushFileBuffers/fsync. The caller order (line, then send) is checked in T001.
- R3 US6: the hash covers max_tokens, reasoning, grammar_sha256, cache_prefix (`audit.cpp:125-129`); keeping the plain values lets the message name them.
- R4 US7: `lock_check.cpp:327` gives `region:malformed`; the window cannot unlock what it cannot read; the way out is the song's lock list or an earlier version.
- R5 US3, Models panel: decision: the panel uses the result of the store's `remove` itself and then reads once, only to add "still stored". Why: a store
  tells "not found" (nothing deleted) from "failed", while a read says nothing about a fault. Alternative: call `AiAccountService::removeKey` (rejected for
  now: at c4f3744e99 it still reports a failed delete of an unreadable key as "nothing stored"; MG-4823 repairs that on its own branch).
- R6 US3 and MG-4855/MG-4741: that branch adds "Key not removed: ..." to the same function for one error code (a test run's refused store name). Where both meet,
  this feature's sentence covers that error too; the extra line goes, and `test_mg4741_window_default_store` looks for the common sentence.
